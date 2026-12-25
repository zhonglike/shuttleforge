// WF-M7 batch24: P0 shared-base sustained regression
// (seven-carrier whitespace/empty/truncated save
// contract, pause freeze, bone-segment resource
// lifecycle), P1 GPU skeletal validation convergence
// (complete weight anomaly matrix coverage proof with
// mutually-exclusive counts, normalize named
// rejections, software dispatch evidence archive),
// P1 RTS scalability (multi-scale 500/1000/5000 +
// 10000 exploratory, latency distribution, queue
// peak, drain, overload recovery, starvation).
// Boundary: software scope only; real-GPU execution/
// performance NOT VERIFIED, gpu_verified=false,
// weight debt OPEN, RTS scalability OPEN. VM
// measurements, not promises.
#include "catch_amalgamated.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <numeric>
#include <string>
#include <vector>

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

double percentile24(std::vector<double> v, double q) {
  std::sort(v.begin(), v.end());
  const std::size_t i = static_cast<std::size_t>(
      q * static_cast<double>(v.size() - 1));
  return v[i];
}

// Whitespace-only trailing accepted; empty, truncated
// (half body), and header-only saves are named
// rejections with live state hash unchanged; valid
// save still loads afterwards.
template <typename Session, typename Make, typename Play>
void whitespace_contract(Make make, Play play) {
  auto s = make();
  play(s);
  const std::string save = s.serialize_save();
  const auto hash = s.state_hash();
  auto restored = make();
  REQUIRE(restored.load_save(save + " \n\t\r\n").ok());
  REQUIRE(restored.state_hash() == hash);
  REQUIRE(!restored.load_save("").ok());
  REQUIRE(restored.state_hash() == hash);
  REQUIRE(!restored.load_save(save.substr(0, save.size() / 2)).ok());
  REQUIRE(restored.state_hash() == hash);
  const std::size_t nl = save.find('\n');
  REQUIRE(nl != std::string::npos);
  REQUIRE(!restored.load_save(save.substr(0, nl + 1)).ok());
  REQUIRE(restored.state_hash() == hash);
  REQUIRE(!restored.load_save(save + " x").ok());
  REQUIRE(restored.state_hash() == hash);
  REQUIRE(restored.load_save(save).ok());
  REQUIRE(restored.state_hash() == hash);
}

Skeleton chain3_24() {
  Skeleton skel;
  skel.joint_names = {"root", "elbow", "tip"};
  skel.parents = {-1, 0, 1};
  skel.bind_pose = {JointPose{}, JointPose{}, JointPose{}};
  skel.bind_pose[1].translation = {1, 0, 0};
  skel.bind_pose[2].translation = {1, 0, 0};
  return skel;
}

SkinVertex vert24(std::array<std::int32_t, 4> j,
                  std::array<float, 4> w) {
  SkinVertex v;
  v.position = {1, 0, 0};
  v.normal = {0, 1, 0};
  v.joints = j;
  v.weights = w;
  return v;
}

}  // namespace

TEST_CASE("b24 seven-carrier whitespace empty truncated pause lifecycle",
          "[framework][b24]") {
  whitespace_contract<Platformer2dSession>(
      [] {
        return Platformer2dSession::create(platformer2d_default_level())
            .value();
      },
      [](Platformer2dSession& s) {
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(1.0, f == 10).ok());
      });
  whitespace_contract<ArpgSession>(
      [] { return ArpgSession::create(arpg_default_level()).value(); },
      [](ArpgSession& s) {
        for (int f = 0; f < 60; ++f)
          REQUIRE(s.frame(0.0, 1.0, f % 20 == 0).ok());
      });
  whitespace_contract<Full3dSession>(
      [] { return Full3dSession::create(full3d_default_level()).value(); },
      [](Full3dSession& s) {
        Full3dInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  whitespace_contract<FpsTpsSession>(
      [] { return FpsTpsSession::create(fpstps_default_level()).value(); },
      [](FpsTpsSession& s) {
        FpsTpsInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  whitespace_contract<RtsTdSession>(
      [] { return RtsTdSession::create(rtstd_default_td_level()).value(); },
      [](RtsTdSession& s) {
        for (int f = 0; f < 120; ++f) REQUIRE(s.frame().ok());
      });
  whitespace_contract<GalVnSession>(
      [] { return GalVnSession::create(galvn_default_story()).value(); },
      [](GalVnSession& s) {
        for (int f = 0; f < 3; ++f) {
          if (s.node().kind == GalVnNodeKind::Choice)
            REQUIRE(s.choose(0).ok());
          else
            REQUIRE(s.advance().ok());
        }
      });
  // Seventh carrier: rpg serialize/deserialize.
  {
    RpgWorld world;
    REQUIRE(world.create_player().ok());
    QuestDef q;
    q.id = "b24_quest";
    q.title = "B24";
    q.giver_npc = "innkeeper";
    q.objective_target = 3;
    q.reward_gold = 10;
    REQUIRE(world.define_quest(q).ok());
    REQUIRE(world.accept_quest("b24_quest").ok());
    REQUIRE(world.advance_quest("b24_quest", 1).ok());
    const std::string save = world.serialize();
    RpgWorld restored;
    REQUIRE(restored.define_quest(q).ok());
    REQUIRE(restored.deserialize(save + " \n").ok());
    REQUIRE(restored.serialize() == save);
    REQUIRE(!restored.deserialize("").ok());
    REQUIRE(restored.serialize() == save);
    REQUIRE(!restored.deserialize(save.substr(0, save.size() / 2)).ok());
    REQUIRE(restored.serialize() == save);
  }
  // Pause freeze: RTS pending + hash frozen while
  // paused, resume drains; FPS inputs inert paused.
  {
    auto s = RtsTdSession::create(rtstd_default_rts_level()).value();
    REQUIRE(s.select_box(0.0, 0.0, 32.0, 24.0).value() > 0);
    REQUIRE(s.issue_order(RtsTdOrderKind::AttackMove, 28.5, 11.5).ok());
    REQUIRE(s.frame(true).ok());  // pause toggle on
    REQUIRE(s.paused());
    const auto hash = s.state_hash();
    const auto pending = s.path_stats().pending;
    for (int f = 0; f < 30; ++f) REQUIRE(s.frame().ok());
    REQUIRE(s.state_hash() == hash);
    REQUIRE(s.path_stats().pending == pending);
    REQUIRE(s.frame(true).ok());  // resume
    REQUIRE(!s.paused());
    for (int f = 0; f < 4000 && s.path_stats().pending > 0; ++f)
      REQUIRE(s.frame().ok());
    REQUIRE(s.path_stats().pending == 0);
  }
  {
    auto s = FpsTpsSession::create(fpstps_default_level()).value();
    FpsTpsInput in;
    in.move_z = 1.0;
    for (int f = 0; f < 30; ++f) REQUIRE(s.frame(in).ok());
    FpsTpsInput pause;
    pause.pause_toggle = true;
    REQUIRE(s.frame(pause).ok());
    const auto hash = s.state_hash();
    for (int f = 0; f < 30; ++f) REQUIRE(s.frame(in).ok());
    REQUIRE(s.state_hash() == hash);
    REQUIRE(s.frame(pause).ok());  // resume
    for (int f = 0; f < 30; ++f) REQUIRE(s.frame(in).ok());
    REQUIRE(s.state_hash() != hash);
  }
  // Resource lifecycle: bone segment allocate/write/
  // release/reallocate; stale handle named rejection.
  {
    BoneBufferAllocator alloc(65536);
    auto a = alloc.allocate(3);
    REQUIRE(a.ok());
    const Skeleton skel = chain3_24();
    std::vector<std::uint8_t> packed;
    REQUIRE(pack_bone_buffer(skel, skel.bind_pose, &packed).ok());
    REQUIRE(alloc.write(a.value(), packed).ok());
    REQUIRE(alloc.live_segments() == 1);
    REQUIRE(alloc.release(a.value()).ok());
    REQUIRE(alloc.live_segments() == 0);
    REQUIRE(!alloc.write(a.value(), packed).ok());    // stale
    REQUIRE(!alloc.release(a.value()).ok());          // double free
    auto b = alloc.allocate(3);
    REQUIRE(b.ok());
    REQUIRE(b.value().offset == a.value().offset);    // first-fit reuse
    REQUIRE(b.value().generation != a.value().generation);
    REQUIRE(alloc.write(b.value(), packed).ok());
    REQUIRE(alloc.allocations() == alloc.releases() + 1);
  }
}

TEST_CASE("b24 gpu weight anomaly matrix coverage dispatch archive",
          "[framework][b24]") {
  // Complete matrix: every category, tolerance edges,
  // mutually exclusive counts summing to vertices.
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float inf = std::numeric_limits<float>::infinity();
  SkinMesh mesh;
  // prepared x4 (incl. tolerance edges, multi-joint)
  mesh.vertices.push_back(vert24({0, -1, -1, -1}, {1, 0, 0, 0}));
  mesh.vertices.push_back(vert24({0, 1, 2, -1}, {0.5f, 0.25f, 0.25f, 0}));
  mesh.vertices.push_back(vert24({0, -1, -1, -1}, {1.0000005f, 0, 0, 0}));
  mesh.vertices.push_back(vert24({2, -1, -1, -1}, {0.9999995f, 0, 0, 0}));
  // needs_normalize x3
  mesh.vertices.push_back(vert24({0, -1, -1, -1}, {2, 0, 0, 0}));
  mesh.vertices.push_back(vert24({0, 1, -1, -1}, {0.25f, 0.25f, 0, 0}));
  mesh.vertices.push_back(vert24({0, -1, -1, -1}, {1.000002f, 0, 0, 0}));
  // zero_sum x2
  mesh.vertices.push_back(vert24({0, -1, -1, -1}, {0, 0, 0, 0}));
  mesh.vertices.push_back(vert24({-1, -1, -1, -1}, {0, 0, 0, 0}));
  // negative x2 (incl. sum==1 with a negative member)
  mesh.vertices.push_back(vert24({0, 1, -1, -1}, {1.5f, -0.5f, 0, 0}));
  mesh.vertices.push_back(vert24({0, -1, -1, -1}, {-1, 0, 0, 0}));
  // non_finite x3
  mesh.vertices.push_back(vert24({0, -1, -1, -1}, {nan, 0, 0, 0}));
  mesh.vertices.push_back(vert24({0, -1, -1, -1}, {inf, 0, 0, 0}));
  mesh.vertices.push_back(vert24({0, 1, -1, -1}, {0.5f, -inf, 0, 0}));
  // positive_without_joint x2
  mesh.vertices.push_back(vert24({-1, -1, -1, -1}, {1, 0, 0, 0}));
  mesh.vertices.push_back(vert24({0, -1, -1, -1}, {0.5f, 0.5f, 0, 0}));
  // joint_out_of_range x3 (==count, far, mixed valid)
  mesh.vertices.push_back(vert24({3, -1, -1, -1}, {1, 0, 0, 0}));
  mesh.vertices.push_back(vert24({99, -1, -1, -1}, {1, 0, 0, 0}));
  mesh.vertices.push_back(vert24({0, 7, -1, -1}, {0.5f, 0.5f, 0, 0}));
  const auto r = classify_skin_weights(mesh, 3);
  REQUIRE(r.vertices == 19);
  REQUIRE(r.prepared == 4);
  REQUIRE(r.needs_normalize == 3);
  REQUIRE(r.zero_sum == 2);
  REQUIRE(r.negative == 2);
  REQUIRE(r.non_finite == 3);
  REQUIRE(r.positive_without_joint == 2);
  REQUIRE(r.joint_out_of_range == 3);
  REQUIRE(r.prepared + r.needs_normalize + r.zero_sum + r.negative +
              r.non_finite + r.positive_without_joint +
              r.joint_out_of_range ==
          r.vertices);
  REQUIRE(!r.gpu_verified);
  std::printf(
      "GPU24 matrix vertices=%zu prepared=%zu needs_normalize=%zu "
      "zero_sum=%zu negative=%zu non_finite=%zu "
      "positive_without_joint=%zu joint_out_of_range=%zu "
      "tol=%.0e gpu_verified=%d\n",
      r.vertices, r.prepared, r.needs_normalize, r.zero_sum,
      r.negative, r.non_finite, r.positive_without_joint,
      r.joint_out_of_range, kSkinWeightSumTolerance,
      r.gpu_verified ? 1 : 0);
  // Normalize: valid renormalizes; each invalid class
  // is a named rejection leaving out untouched.
  {
    SkinMesh raw;
    raw.vertices.push_back(vert24({0, 1, -1, -1}, {2, 2, 0, 0}));
    raw.vertices.push_back(vert24({0, -1, -1, -1}, {1, 0, 0, 0}));
    SkinMesh out;
    WeightNormReport rep;
    REQUIRE(normalize_skin_weights(raw, &out, &rep).ok());
    REQUIRE(rep.renormalized == 1);
    REQUIRE(!rep.gpu_verified);
    const auto after = classify_skin_weights(out, 3);
    REQUIRE(after.prepared == 2);
    const SkinVertex bad[] = {
        vert24({0, -1, -1, -1}, {0, 0, 0, 0}),       // zero sum
        vert24({0, 1, -1, -1}, {1.5f, -0.5f, 0, 0}), // negative
        vert24({0, -1, -1, -1}, {nan, 0, 0, 0}),     // non-finite
        vert24({-1, -1, -1, -1}, {1, 0, 0, 0}),      // no joint
    };
    for (const auto& b : bad) {
      SkinMesh in;
      in.vertices.push_back(b);
      SkinMesh sentinel;
      sentinel.vertices.push_back(vert24({0, -1, -1, -1}, {1, 0, 0, 0}));
      WeightNormReport brep;
      REQUIRE(!normalize_skin_weights(in, &sentinel, &brep).ok());
      REQUIRE(sentinel.vertices.size() == 1);
      REQUIRE(sentinel.vertices[0].weights[0] == 1.0f);
    }
  }
  // Software dispatch evidence archive: 256 prepared
  // vertices (4 groups) through the RHI on the
  // available device (lavapipe software scope here),
  // CPU compare under pre-registered criteria.
  const Skeleton skel = chain3_24();
  auto pose = skel.bind_pose;
  pose[1].rotation = {0, 0, 0.70710678f, 0.70710678f};
  SkinMesh raw;
  for (int i = 0; i < 256; ++i) {
    SkinVertex v;
    v.position = {0.5f + 0.01f * (i % 50), 0.1f * (i % 7),
                  -0.05f * (i % 5)};
    v.normal = {0, 1, 0};
    v.joints = {2, 1, 0, -1};
    v.weights = {1.0f + 0.1f * (i % 3), 2.0f, 1.0f, 0.0f};
    raw.vertices.push_back(v);
  }
  SkinMesh prepared;
  WeightNormReport norm;
  REQUIRE(normalize_skin_weights(raw, &prepared, &norm).ok());
  std::vector<SkinnedVertex> cpu;
  REQUIRE(skin_mesh_cpu(skel, pose, prepared, &cpu).ok());
  BoneBufferAllocator alloc(65536);
  auto segment = alloc.allocate(3);
  REQUIRE(segment.ok());
  std::vector<std::uint8_t> packed;
  REQUIRE(pack_bone_buffer(skel, pose, &packed).ok());
  REQUIRE(alloc.write(segment.value(), packed).ok());
  const auto plan = plan_skinning_dispatch(
      prepared.vertices.size(), 3, segment.value().offset);
  REQUIRE(plan.ok());
  REQUIRE(plan.value().groups_x == 4);

  wf::rhi::DeviceDesc desc;
  desc.enable_validation = true;
  auto created = wf::rhi::Device::create(desc);
  REQUIRE(created.ok());
  auto& device = *created.value();
  REQUIRE(device.capabilities().compute);
  REQUIRE(device.capabilities().storage_buffer);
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
  const std::size_t vcount = prepared.vertices.size();
  const auto bones_buf =
      make_buffer(alloc.bytes().size(), alloc.bytes().data());
  std::vector<std::uint8_t> vin(vcount * kSkinningVertexInBytes, 0);
  for (std::size_t i = 0; i < vcount; ++i) {
    std::uint8_t* p = vin.data() + i * kSkinningVertexInBytes;
    const SkinVertex& v = prepared.vertices[i];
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
    dispatched[i].position = {out[i * 8], out[i * 8 + 1], out[i * 8 + 2]};
    dispatched[i].normal = {out[i * 8 + 4], out[i * 8 + 5],
                            out[i * 8 + 6]};
    const auto& p = prepared.vertices[i].position;
    radius = std::max(radius, std::sqrt(double(p.x) * p.x +
                                        double(p.y) * p.y +
                                        double(p.z) * p.z));
  }
  SkinCompareReport cmp;
  REQUIRE(compare_skinned_vertices(cpu, dispatched, radius, &cmp).ok());
  std::printf(
      "GPU24 dispatch device=%s software=%d vertices=%zu groups=%u "
      "max_pos_err=%.3g tol=%.3g max_normal_deg=%.3g within=%d "
      "validation=%llu gpu_verified=%d\n",
      device.info().name.c_str(),
      device.info().software_device ? 1 : 0, vcount,
      plan.value().groups_x, cmp.max_position_error,
      cmp.position_tolerance, cmp.max_normal_angle_deg,
      cmp.within_criteria ? 1 : 0,
      static_cast<unsigned long long>(device.validation_error_count()),
      cmp.gpu_verified ? 1 : 0);
  REQUIRE(cmp.within_criteria);
  REQUIRE(!cmp.gpu_verified);
  device.destroy_descriptor_set(set.value());
  device.destroy_compute_pipeline(pipeline.value());
  device.destroy_shader_module(shader.value());
  device.destroy_buffer(bones_buf);
  device.destroy_buffer(vin_buf);
  device.destroy_buffer(vout_buf);
}

TEST_CASE("b24 rts scalability multi-scale latency recovery",
          "[framework][b24]") {
  // Multi-scale sustained waves with obstacle toggling
  // and burst reorder; per-scale frame latency
  // distribution, queue peak, drain, overload
  // recovery, accounting identity, no starvation.
  // 10000 is exploratory. VM measurement, not a
  // promise; scalability debt stays OPEN.
  struct Scale { int units; int waves; };
  const Scale scales[] = {{500, 4}, {1000, 4}, {5000, 8}, {10000, 2}};
  const double goals[][2] = {{88.5, 48.5}, {20.5, 20.5},
                             {88.5, 80.5}, {30.5, 70.5},
                             {15.5, 48.5}, {70.5, 15.5},
                             {48.5, 88.5}, {88.5, 20.5}};
  for (const auto scale : scales) {
    RtsTdLevelDesc d;
    d.grid_w = 96;
    d.grid_h = 96;
    d.base_cell = 48 * 96 + 2;
    d.enemy_base_cell = 48 * 96 + 93;
    d.enemy_base_hp = 1e9;
    d.base_hp = 1e9;
    d.config.time_limit_s = 3600.0;
    const int half = scale.units / 2;
    for (int i = 0; i < half; ++i)
      d.units.push_back({true, 6.0 + (i % 20) * 0.9,
                         std::min(8.0 + (i / 20) * 0.9, 90.0), 0.0});
    for (int i = 0; i < scale.units - half; ++i)
      d.units.push_back({false, 72.0 + (i % 20) * 0.9,
                         std::min(8.0 + (i / 20) * 0.9, 90.0), 0.0});
    auto s = RtsTdSession::create(d).value();
    const std::uint64_t bytes_before = s.state_bytes_estimate();
    std::vector<double> frame_ms;
    std::vector<double> drain_frames;
    std::int64_t max_pending = 0;
    for (int wave = 0; wave < scale.waves; ++wave) {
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
        REQUIRE(pending <= scale.units);
        max_pending = std::max(max_pending, pending);
        if (wave % 4 == 3 && !burst_done && frames == 2 && pending > 0) {
          REQUIRE(s.select_box(0.0, 0.0, 96.0, 96.0).value() > 0);
          REQUIRE(s.issue_order(RtsTdOrderKind::AttackMove,
                                goals[(wave + 3) % 8][0],
                                goals[(wave + 3) % 8][1])
                      .ok());
          burst_done = true;
        }
        if (pending == 0 &&
            (wave % 4 != 3 || burst_done || frames >= 10))
          break;
      }
      REQUIRE(s.path_stats().pending == 0);  // no starvation
      drain_frames.push_back(frames);
      std::printf("STAB24 wave units=%d wave=%d drain=%d pending=%lld\n",
                  scale.units, wave, frames,
                  static_cast<long long>(s.path_stats().pending));
    }
    // Overload recovery: full-army reorder, measure
    // frames until the queue drains back to zero.
    REQUIRE(s.select_box(0.0, 0.0, 96.0, 96.0).value() > 0);
    REQUIRE(s.issue_order(RtsTdOrderKind::AttackMove, 48.5, 48.5).ok());
    REQUIRE(s.frame().ok());  // enqueue happens on frame
    int recovery_frames = 1;
    for (int f = 0; f < 8000 && s.path_stats().pending > 0; ++f) {
      REQUIRE(s.frame().ok());
      ++recovery_frames;
    }
    REQUIRE(s.path_stats().pending == 0);
    const auto stats = s.path_stats();
    REQUIRE(stats.requests_enqueued ==
            stats.requests_served + stats.cancelled +
                stats.stale_discarded);
    REQUIRE(stats.cache_entries <= 8192);
    const double mean =
        std::accumulate(frame_ms.begin(), frame_ms.end(), 0.0) /
        static_cast<double>(frame_ms.size());
    const double hit_rate =
        stats.cache_hits + stats.cache_misses == 0
            ? 0.0
            : static_cast<double>(stats.cache_hits) /
                  static_cast<double>(stats.cache_hits +
                                      stats.cache_misses);
    std::printf(
        "STAB24 units=%d waves=%d frames=%zu mean_ms=%.3f "
        "p50_ms=%.3f p95_ms=%.3f p99_ms=%.3f max_ms=%.3f "
        "drain_p50=%.0f drain_p95=%.0f drain_p99=%.0f "
        "max_pending=%lld recovery_frames=%d enqueued=%llu "
        "served=%llu cancelled=%llu stale=%llu hit_rate=%.3f "
        "cache_entries=%zu bytes_before=%llu bytes_after=%llu\n",
        scale.units, scale.waves, frame_ms.size(), mean,
        percentile24(frame_ms, 0.50), percentile24(frame_ms, 0.95),
        percentile24(frame_ms, 0.99),
        *std::max_element(frame_ms.begin(), frame_ms.end()),
        percentile24(drain_frames, 0.50),
        percentile24(drain_frames, 0.95),
        percentile24(drain_frames, 0.99),
        static_cast<long long>(max_pending), recovery_frames,
        static_cast<unsigned long long>(stats.requests_enqueued),
        static_cast<unsigned long long>(stats.requests_served),
        static_cast<unsigned long long>(stats.cancelled),
        static_cast<unsigned long long>(stats.stale_discarded),
        hit_rate, stats.cache_entries,
        static_cast<unsigned long long>(bytes_before),
        static_cast<unsigned long long>(s.state_bytes_estimate()));
    REQUIRE(s.alive_count(true) > 0);
  }
}
