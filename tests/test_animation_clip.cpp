// Channel animation + CPU skinning tests (2026-12-25):
// STEP/LINEAR/CUBICSPLINE sampling, root motion, masked
// blend, additive, FK/palette/strict skinning, IK
// correction order, and glTF skins/animations parsing on
// program-constructed GLB bytes. Real model files and GPU
// skinning NOT verified by this suite.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstring>
#include <string>

#include "weftforge/assets/import_parsers.h"
#include "weftforge/framework/animation_clip.h"

using namespace wf;
using namespace wf::framework;

namespace {
constexpr float kPi = 3.14159265358979f;
AnimQuat axis_angle(AnimVec3 axis, float deg) {
  float half = deg * kPi / 360.0f;
  float s = std::sin(half);
  return {axis.x * s, axis.y * s, axis.z * s, std::cos(half)};
}
bool near(float a, float b, float eps = 1e-4f) {
  return std::fabs(a - b) < eps;
}
bool near3(AnimVec3 a, AnimVec3 b, float eps = 1e-4f) {
  return near(a.x, b.x, eps) && near(a.y, b.y, eps) && near(a.z, b.z, eps);
}
Skeleton three_joint() {
  Skeleton sk;
  sk.joint_names = {"root", "spine", "arm"};
  sk.parents = {-1, 0, 1};
  sk.bind_pose = {JointPose{}, JointPose{}, JointPose{}};
  sk.bind_pose[1].translation = {0, 1, 0};
  sk.bind_pose[2].translation = {0.5f, 0, 0};
  return sk;
}
AnimChannel vec_channel(std::size_t joint, AnimPath path, AnimInterp interp,
                        std::vector<Vec3Key> keys) {
  AnimChannel ch;
  ch.joint = joint;
  ch.path = path;
  ch.interp = interp;
  ch.vec_keys = std::move(keys);
  return ch;
}
}  // namespace

TEST_CASE("channel sampling step linear cubic seam clamp",
          "[anim_clip][sample]") {
  Skeleton sk = three_joint();
  ChannelClip clip;
  clip.name = "move";
  clip.duration_s = 2.0f;
  clip.loop = true;
  // Root x: 0 -> 2 linear. Spine y: step. Arm x: cubic
  // Hermite p0=0 out-tangent 2, p1=1 in-tangent 0 over 1s.
  clip.channels.push_back(vec_channel(
      0, AnimPath::Translation, AnimInterp::Linear,
      {{0, {0, 0, 0}, {}, {}}, {2, {2, 0, 0}, {}, {}}}));
  clip.channels.push_back(vec_channel(
      1, AnimPath::Translation, AnimInterp::Step,
      {{0, {0, 1, 0}, {}, {}}, {1, {0, 3, 0}, {}, {}}}));
  clip.channels.push_back(vec_channel(
      2, AnimPath::Translation, AnimInterp::CubicSpline,
      {{0, {0, 0, 0}, {0, 0, 0}, {2, 0, 0}},
       {1, {1, 0, 0}, {0, 0, 0}, {0, 0, 0}},
       {2, {1, 0, 0}, {0, 0, 0}, {0, 0, 0}}}));
  // Arm rotation: identity -> rotY90 linear (slerp).
  AnimChannel rot;
  rot.joint = 2;
  rot.path = AnimPath::Rotation;
  rot.interp = AnimInterp::Linear;
  rot.quat_keys = {{0, AnimQuat{}, {}, {}},
                   {2, axis_angle({0, 1, 0}, 90), {}, {}}};
  clip.channels.push_back(rot);

  std::vector<JointPose> pose;
  REQUIRE(sample_channel_clip(sk, clip, 0.5f, &pose).ok());
  REQUIRE(near(pose[0].translation.x, 0.5f));       // linear
  REQUIRE(near(pose[1].translation.y, 1.0f));       // step holds
  REQUIRE(near(pose[2].translation.x, 0.75f));      // Hermite midpoint
  // Hermite endpoint derivative = out tangent (2/s).
  std::vector<JointPose> p_eps;
  REQUIRE(sample_channel_clip(sk, clip, 0.001f, &p_eps).ok());
  float deriv = p_eps[2].translation.x / 0.001f;
  REQUIRE(deriv > 1.9f);
  REQUIRE(deriv < 2.01f);
  // Slerp halfway = rotY45.
  REQUIRE(sample_channel_clip(sk, clip, 1.0f, &pose).ok());
  REQUIRE(near(pose[1].translation.y, 3.0f));  // step jumped at key
  REQUIRE(near(pose[2].rotation.y, std::sin(kPi / 8), 1e-5f));
  REQUIRE(near(pose[2].rotation.w, std::cos(kPi / 8), 1e-5f));
  // Loop seam: t == duration wraps to start exactly.
  std::vector<JointPose> p_start, p_seam, p_before;
  REQUIRE(sample_channel_clip(sk, clip, 0.0f, &p_start).ok());
  REQUIRE(sample_channel_clip(sk, clip, 2.0f, &p_seam).ok());
  REQUIRE(p_seam[0].translation.x == p_start[0].translation.x);
  REQUIRE(sample_channel_clip(sk, clip, 1.999f, &p_before).ok());
  REQUIRE(near(p_before[0].translation.x, 1.999f, 1e-3f));
  REQUIRE(sample_channel_clip(sk, clip, -0.5f, &pose).ok());
  REQUIRE(near(pose[0].translation.x, 1.5f));  // negative wraps
  // Non-loop clamps both ends.
  clip.loop = false;
  REQUIRE(sample_channel_clip(sk, clip, 5.0f, &pose).ok());
  REQUIRE(near(pose[0].translation.x, 2.0f));
  REQUIRE(sample_channel_clip(sk, clip, -1.0f, &pose).ok());
  REQUIRE(near(pose[0].translation.x, 0.0f));
  // Unchannelled component keeps bind pose.
  REQUIRE(near3(pose[1].scale, {1, 1, 1}));
  // Validation rejections.
  ChannelClip bad = clip;
  bad.channels[0].vec_keys[1].time_s = 0.0f;  // not increasing
  REQUIRE(!sample_channel_clip(sk, bad, 0, &pose).ok());
  bad = clip;
  bad.channels[0].joint = 9;
  REQUIRE(!sample_channel_clip(sk, bad, 0, &pose).ok());
  bad = clip;
  bad.duration_s = 0;
  REQUIRE(!sample_channel_clip(sk, bad, 0, &pose).ok());
  REQUIRE(normalize_clip_time(3.0f, 2.0f, true) == 1.0f);
  REQUIRE(normalize_clip_time(3.0f, 2.0f, false) == 2.0f);
}

TEST_CASE("root motion extract and apply switches", "[anim_clip][root]") {
  Skeleton sk = three_joint();
  ChannelClip clip;
  clip.name = "walk";
  clip.duration_s = 2.0f;
  clip.channels.push_back(vec_channel(
      0, AnimPath::Translation, AnimInterp::Linear,
      {{0, {0, 0, 0}, {}, {}}, {2, {3, 0, 0}, {}, {}}}));
  std::vector<JointPose> pose;
  RootMotion rm;
  // In-pose: motion stays, delta still reported.
  REQUIRE(sample_channel_clip(sk, clip, 1.0f, &pose, &rm).ok());
  REQUIRE(near(pose[0].translation.x, 1.5f));
  REQUIRE(near3(rm.translation_delta, {1.5f, 0, 0}));
  REQUIRE(!rm.extracted);
  // Extracted: pose root held at clip start.
  SampleOptions opt;
  opt.extract_root_motion = true;
  REQUIRE(sample_channel_clip(sk, clip, 1.0f, &pose, &rm, opt).ok());
  REQUIRE(near(pose[0].translation.x, 0.0f));
  REQUIRE(rm.extracted);
  REQUIRE(near3(rm.translation_delta, {1.5f, 0, 0}));
  // Apply: entity facing rotY90, delta +x becomes -z.
  AnimVec3 pos{10, 0, 0};
  AnimQuat facing = axis_angle({0, 1, 0}, 90);
  apply_root_motion(&pos, &facing, rm);
  REQUIRE(near3(pos, {10, 0, -1.5f}, 1e-5f));
}

TEST_CASE("masked blend and additive layers", "[anim_clip][blend]") {
  std::vector<JointPose> a(3), b(3);
  for (int i = 0; i < 3; ++i) b[i].translation = {10, 0, 0};
  std::vector<JointPose> out;
  // Upper/lower split mask: joint1 untouched exactly.
  REQUIRE(blend_masked(a, b, 1.0f, {1.0f, 0.0f, 0.5f}, &out).ok());
  REQUIRE(near(out[0].translation.x, 10.0f));
  REQUIRE(out[1].translation.x == 0.0f);
  REQUIRE(near(out[2].translation.x, 5.0f));
  // Weight scales mask product; sums stay convex.
  REQUIRE(blend_masked(a, b, 0.5f, {}, &out).ok());
  REQUIRE(near(out[0].translation.x, 5.0f));
  REQUIRE(!blend_masked(a, b, 1.5f, {}, &out).ok());       // rejected
  REQUIRE(!blend_masked(a, b, 0.5f, {1, 1}, &out).ok());   // mask size
  REQUIRE(!blend_masked(a, b, 0.5f, {1, 2, 1}, &out).ok());

  // Additive: rotZ90 over identity ref at w=0.5 => rotZ45;
  // translation delta (2-1)*0.5 = +0.5; masked joint kept.
  std::vector<JointPose> base(3), add(3), ref(3);
  for (int i = 0; i < 3; ++i) {
    add[i].rotation = axis_angle({0, 0, 1}, 90);
    add[i].translation = {2, 0, 0};
    ref[i].translation = {1, 0, 0};
  }
  REQUIRE(apply_additive(add, ref, 0.5f, {1.0f, 0.0f, 1.0f}, &base).ok());
  REQUIRE(near(base[0].rotation.z, std::sin(kPi / 8), 1e-5f));
  REQUIRE(near(base[0].rotation.w, std::cos(kPi / 8), 1e-5f));
  REQUIRE(near(base[0].translation.x, 0.5f));
  REQUIRE(base[1].rotation.z == 0.0f);
  REQUIRE(base[1].translation.x == 0.0f);
  ref[0].scale.x = 0;
  std::vector<JointPose> base2(3);
  REQUIRE(!apply_additive(add, ref, 0.5f, {}, &base2).ok());
}

TEST_CASE("FK palette CPU skinning analytic strict correction order",
          "[anim_clip][skin]") {
  Skeleton sk;
  sk.joint_names = {"root", "child"};
  sk.parents = {-1, 0};
  sk.bind_pose = {JointPose{}, JointPose{}};
  sk.bind_pose[0].translation = {1, 0, 0};
  sk.bind_pose[1].translation = {1, 0, 0};  // bind world (2,0,0)
  // Pose: root rotZ90 at (1,0,0); child local unchanged.
  std::vector<JointPose> pose = sk.bind_pose;
  pose[0].rotation = axis_angle({0, 0, 1}, 90);
  std::vector<AnimMat4> world, inv_bind, palette;
  REQUIRE(compute_world_matrices(sk, pose, &world).ok());
  // Child world translation = root_t + Rz90*(1,0,0) = (1,1,0).
  REQUIRE(near(world[1].m[0][3], 1.0f, 1e-5f));
  REQUIRE(near(world[1].m[1][3], 1.0f, 1e-5f));
  REQUIRE(compute_inverse_bind(sk, &inv_bind).ok());
  REQUIRE(build_skin_palette(world, inv_bind, &palette).ok());
  // Vertex at bind child origin, fully child-weighted,
  // lands at posed child origin.
  SkinVertex v;
  v.position = {2, 0, 0};
  v.normal = {1, 0, 0};
  v.joints = {1, -1, -1, -1};
  v.weights = {1, 0, 0, 0};
  std::vector<SkinnedVertex> skinned;
  REQUIRE(skin_vertices_cpu(palette, {v}, true, &skinned).ok());
  REQUIRE(near3(skinned[0].position, {1, 1, 0}, 1e-5f));
  REQUIRE(near3(skinned[0].normal, {0, 1, 0}, 1e-5f));  // renormalized
  // 50/50 identity vs +2x palette => +1x.
  AnimMat4 shift = AnimMat4::identity();
  shift.m[0][3] = 2.0f;
  SkinVertex v2;
  v2.position = {0, 0, 0};
  v2.joints = {0, 1, -1, -1};
  v2.weights = {0.5f, 0.5f, 0, 0};
  REQUIRE(skin_vertices_cpu({AnimMat4::identity(), shift}, {v2}, true,
                            &skinned)
              .ok());
  REQUIRE(near(skinned[0].position.x, 1.0f));
  // Strict weights: sum 0.5 rejected, out untouched;
  // non-strict normalizes.
  v2.weights = {0.25f, 0.25f, 0, 0};
  std::vector<SkinnedVertex> keep = skinned;
  REQUIRE(!skin_vertices_cpu({AnimMat4::identity(), shift}, {v2}, true,
                             &skinned)
               .ok());
  REQUIRE(skinned[0].position.x == keep[0].position.x);
  REQUIRE(skin_vertices_cpu({AnimMat4::identity(), shift}, {v2}, false,
                            &skinned)
              .ok());
  REQUIRE(near(skinned[0].position.x, 1.0f));
  v2.joints = {0, 7, -1, -1};
  v2.weights = {0.5f, 0.5f, 0, 0};
  REQUIRE(!skin_vertices_cpu({AnimMat4::identity(), shift}, {v2}, false,
                             &skinned)
               .ok());
  v2.joints = {0, 1, -1, -1};
  v2.weights = {0, 0, 0, 0};
  REQUIRE(!skin_vertices_cpu({AnimMat4::identity(), shift}, {v2}, false,
                             &skinned)
               .ok());
  // Column-major round trip (glTF verbatim matrices).
  AnimMat4 rt = AnimMat4::from_column_major(shift.to_column_major());
  REQUIRE(rt.m[0][3] == 2.0f);
  REQUIRE(shift.to_column_major()[12] == 2.0f);

  // IK correction order: correction rotates local pose
  // before FK/palette, so the vertex follows.
  Skeleton one;
  one.joint_names = {"root"};
  one.parents = {-1};
  one.bind_pose = {JointPose{}};
  std::vector<AnimMat4> one_inv;
  REQUIRE(compute_inverse_bind(one, &one_inv).ok());
  SkinVertex tip;
  tip.position = {1, 0, 0};
  tip.joints = {0, -1, -1, -1};
  tip.weights = {1, 0, 0, 0};
  REQUIRE(skin_with_corrections(one, one.bind_pose, {}, one_inv, {tip},
                                true, &skinned)
              .ok());
  REQUIRE(near3(skinned[0].position, {1, 0, 0}));
  PoseCorrection corr{0, axis_angle({0, 0, 1}, 90)};
  REQUIRE(skin_with_corrections(one, one.bind_pose, {corr}, one_inv,
                                {tip}, true, &skinned)
              .ok());
  REQUIRE(near3(skinned[0].position, {0, 1, 0}, 1e-5f));
  PoseCorrection bad_corr{5, axis_angle({0, 0, 1}, 90)};
  REQUIRE(!skin_with_corrections(one, one.bind_pose, {bad_corr}, one_inv,
                                 {tip}, true, &skinned)
               .ok());
}

// ---- Synthetic GLB with skin + animation ----------------
namespace {
struct BinBuilder {
  std::vector<std::uint8_t> data;
  std::size_t add_floats(const std::vector<float>& fs) {
    while (data.size() % 4) data.push_back(0);
    std::size_t off = data.size();
    for (float f : fs) {
      std::uint32_t u;
      std::memcpy(&u, &f, 4);
      for (int k = 0; k < 4; ++k) data.push_back((u >> (8 * k)) & 0xff);
    }
    return off;
  }
  std::size_t add_bytes(const std::vector<std::uint8_t>& bs) {
    while (data.size() % 4) data.push_back(0);
    std::size_t off = data.size();
    data.insert(data.end(), bs.begin(), bs.end());
    return off;
  }
  std::size_t add_u16(const std::vector<std::uint16_t>& vs) {
    while (data.size() % 4) data.push_back(0);
    std::size_t off = data.size();
    for (std::uint16_t v : vs) {
      data.push_back(v & 0xff);
      data.push_back((v >> 8) & 0xff);
    }
    return off;
  }
};
std::vector<std::uint8_t> make_glb2(const std::string& json,
                                    const std::vector<std::uint8_t>& bin) {
  std::string j = json;
  while (j.size() % 4) j.push_back(' ');
  std::vector<std::uint8_t> b = bin;
  while (b.size() % 4) b.push_back(0);
  std::vector<std::uint8_t> out;
  auto u32 = [&](std::uint32_t x) {
    for (int k = 0; k < 4; ++k) out.push_back((x >> (8 * k)) & 0xff);
  };
  u32(0x46546C67u);
  u32(2);
  u32(static_cast<std::uint32_t>(12 + 8 + j.size() + 8 + b.size()));
  u32(static_cast<std::uint32_t>(j.size()));
  u32(0x4E4F534Au);
  out.insert(out.end(), j.begin(), j.end());
  u32(static_cast<std::uint32_t>(b.size()));
  u32(0x004E4942u);
  out.insert(out.end(), b.begin(), b.end());
  return out;
}
// Skinned quad + 2-joint skin + translation/rotation anim.
// Returns JSON; bin filled. Accessor indices:
// 0 pos,1 joints,2 weights,3 indices,4 IBM,5 times,
// 6 translation values,7 rotation cubic values.
std::string skinned_json(BinBuilder& bin) {
  std::size_t pos_off = bin.add_floats(
      {0,0,0, 1,0,0, 1,1,0, 0,1,0});
  std::size_t j_off = bin.add_bytes(
      {0,1,0,0, 0,1,0,0, 1,0,0,0, 1,0,0,0});
  std::size_t w_off = bin.add_floats(
      {1,0,0,0, 0.5f,0.5f,0,0, 1,0,0,0, 0.25f,0.75f,0,0});
  std::size_t idx_off = bin.add_u16({0, 1, 2, 0, 2, 3});
  // IBM: joint0 identity; joint1 translate -1y column-major.
  std::vector<float> ibm(32, 0.0f);
  ibm[0] = ibm[5] = ibm[10] = ibm[15] = 1.0f;
  ibm[16 + 0] = ibm[16 + 5] = ibm[16 + 10] = ibm[16 + 15] = 1.0f;
  ibm[16 + 13] = -1.0f;
  std::size_t ibm_off = bin.add_floats(ibm);
  std::size_t times_off = bin.add_floats({0.0f, 1.0f});
  std::size_t trans_off = bin.add_floats({0, 1, 0, 0, 1, 2});
  float s45 = std::sin(kPi / 4), c45 = std::cos(kPi / 4);
  // Cubic rotation keys: [in, value, out] per key.
  std::size_t rot_off = bin.add_floats({
      0,0,0,0,  0,0,0,1,      0,0,0.5f,0,   // key0
      0,0,0.5f,0, 0,0,s45,c45, 0,0,0,0});   // key1 rotZ90
  auto view = [](std::size_t off, std::size_t len) {
    return "{\"buffer\":0,\"byteOffset\":" + std::to_string(off) +
           ",\"byteLength\":" + std::to_string(len) + "}";
  };
  std::string json = "{\"asset\":{\"version\":\"2.0\"},";
  json += "\"buffers\":[{\"byteLength\":" +
          std::to_string(bin.data.size()) + "}],";
  json += "\"bufferViews\":[" + view(pos_off, 48) + "," + view(j_off, 16) +
          "," + view(w_off, 64) + "," + view(idx_off, 12) + "," +
          view(ibm_off, 128) + "," + view(times_off, 8) + "," +
          view(trans_off, 24) + "," + view(rot_off, 96) + "],";
  json += R"("accessors":[
    {"bufferView":0,"componentType":5126,"count":4,"type":"VEC3"},
    {"bufferView":1,"componentType":5121,"count":4,"type":"VEC4"},
    {"bufferView":2,"componentType":5126,"count":4,"type":"VEC4"},
    {"bufferView":3,"componentType":5123,"count":6,"type":"SCALAR"},
    {"bufferView":4,"componentType":5126,"count":2,"type":"MAT4"},
    {"bufferView":5,"componentType":5126,"count":2,"type":"SCALAR"},
    {"bufferView":6,"componentType":5126,"count":2,"type":"VEC3"},
    {"bufferView":7,"componentType":5126,"count":6,"type":"VEC4"}],
    "meshes":[{"name":"quad","primitives":[{"attributes":{
      "POSITION":0,"JOINTS_0":1,"WEIGHTS_0":2},"indices":3}]}],
    "nodes":[
      {"name":"root","children":[1,3]},
      {"name":"hips","children":[2],"translation":[0,1,0]},
      {"name":"spine","translation":[0,0.5,0]},
      {"name":"meshnode","mesh":0,"skin":0}],
    "skins":[{"name":"skin","joints":[1,2],"skeleton":0,
              "inverseBindMatrices":4}],
    "animations":[{"name":"walk",
      "samplers":[
        {"input":5,"output":6,"interpolation":"LINEAR"},
        {"input":5,"output":7,"interpolation":"CUBICSPLINE"}],
      "channels":[
        {"sampler":0,"target":{"node":1,"path":"translation"}},
        {"sampler":1,"target":{"node":2,"path":"rotation"}}]}]})";
  return json;
}
}  // namespace

TEST_CASE("glTF skin animation parse and feed sampling skinning",
          "[anim_clip][gltf]") {
  using namespace wf::assetpipe;
  BinBuilder bin;
  std::string json = skinned_json(bin);
  auto glb = make_glb2(json, bin.data);
  auto r = parse_gltf(glb.data(), glb.size(), "skinned.glb");
  REQUIRE(r.ok());
  REQUIRE(r.skins.size() == 1);
  REQUIRE(r.skins[0].joints == std::vector<int>{1, 2});
  REQUIRE(r.skins[0].skeleton == 0);
  REQUIRE(r.skins[0].has_inverse_bind);
  REQUIRE(r.skins[0].inverse_bind_matrices.size() == 2);
  REQUIRE(r.skins[0].inverse_bind_matrices[1][13] == -1.0f);
  REQUIRE(r.nodes[3].skin == 0);
  const auto& prim = r.meshes[0].primitives[0];
  REQUIRE(prim.joints0.size() == 4);
  REQUIRE(prim.joints0[1] == std::array<int, 4>{0, 1, 0, 0});
  REQUIRE(prim.weights0[3] == std::array<float, 4>{0.25f, 0.75f, 0, 0});
  REQUIRE(r.animations.size() == 1);
  REQUIRE(r.animations[0].name == "walk");
  REQUIRE(r.animations[0].duration_s == 1.0f);
  REQUIRE(r.animations[0].samplers[0].interp == GltfInterp::Linear);
  REQUIRE(r.animations[0].samplers[1].interp == GltfInterp::CubicSpline);
  REQUIRE(r.animations[0].samplers[1].values.size() == 24);
  REQUIRE(r.animations[0].channels[1].path == "rotation");

  // Bridge parsed data into the runtime model manually
  // (documented caller step): skeleton from skin joints,
  // channels from samplers, IBM verbatim into palette.
  Skeleton sk;
  sk.joint_names = {"hips", "spine"};
  sk.parents = {-1, 0};
  sk.bind_pose = {JointPose{}, JointPose{}};
  sk.bind_pose[0].translation = {0, 1, 0};
  sk.bind_pose[1].translation = {0, 0.5f, 0};
  ChannelClip clip;
  clip.name = "walk";
  clip.duration_s = r.animations[0].duration_s;
  AnimChannel trans;
  trans.joint = 0;
  trans.path = AnimPath::Translation;
  trans.interp = AnimInterp::Linear;
  const auto& ts = r.animations[0].samplers[0];
  for (std::size_t k = 0; k < ts.times.size(); ++k)
    trans.vec_keys.push_back(
        {ts.times[k],
         {ts.values[k * 3], ts.values[k * 3 + 1], ts.values[k * 3 + 2]},
         {},
         {}});
  clip.channels.push_back(trans);
  AnimChannel rot;
  rot.joint = 1;
  rot.path = AnimPath::Rotation;
  rot.interp = AnimInterp::CubicSpline;
  const auto& rs = r.animations[0].samplers[1];
  for (std::size_t k = 0; k < rs.times.size(); ++k) {
    const float* v = &rs.values[k * 12];
    rot.quat_keys.push_back({rs.times[k],
                             {v[4], v[5], v[6], v[7]},
                             {v[0], v[1], v[2], v[3]},
                             {v[8], v[9], v[10], v[11]}});
  }
  clip.channels.push_back(rot);
  std::vector<JointPose> pose;
  REQUIRE(sample_channel_clip(sk, clip, 0.5f, &pose).ok());
  REQUIRE(near3(pose[0].translation, {0, 1, 1}));  // z halfway 0->2
  float qlen = std::sqrt(pose[1].rotation.x * pose[1].rotation.x +
                         pose[1].rotation.y * pose[1].rotation.y +
                         pose[1].rotation.z * pose[1].rotation.z +
                         pose[1].rotation.w * pose[1].rotation.w);
  REQUIRE(near(qlen, 1.0f, 1e-5f));
  REQUIRE(pose[1].rotation.z > 0.1f);  // rotating toward rotZ90
  // Skin quad vertices with imported IBM palette at bind
  // pose: joint0 identity IBM, joint1 IBM -1y; bind world
  // hips (0,1,0), spine (0,1.5,0) => palette1 = +0.5y.
  std::vector<AnimMat4> world, palette;
  REQUIRE(compute_world_matrices(sk, sk.bind_pose, &world).ok());
  std::vector<AnimMat4> ibm;
  for (const auto& m : r.skins[0].inverse_bind_matrices)
    ibm.push_back(AnimMat4::from_column_major(m));
  REQUIRE(build_skin_palette(world, ibm, &palette).ok());
  std::vector<SkinVertex> verts;
  for (std::size_t i = 0; i < prim.mesh.positions.size(); ++i) {
    SkinVertex v;
    v.position = {prim.mesh.positions[i][0], prim.mesh.positions[i][1],
                  prim.mesh.positions[i][2]};
    v.normal = {0, 0, 1};
    for (int k = 0; k < 4; ++k) {
      v.joints[k] = prim.joints0[i][k];
      v.weights[k] = prim.weights0[i][k];
    }
    verts.push_back(v);
  }
  std::vector<SkinnedVertex> skinned;
  REQUIRE(skin_vertices_cpu(palette, verts, true, &skinned).ok());
  // v0: joint0 only, palette0 = translate +1y.
  REQUIRE(near3(skinned[0].position, {0, 1, 0}, 1e-5f));
  // v2 (1,1,0): joint1 only, palette1 = translate +0.5y.
  REQUIRE(near3(skinned[2].position, {1, 1.5f, 0}, 1e-5f));
}

TEST_CASE("glTF skin animation named rejections", "[anim_clip][gltf]") {
  using namespace wf::assetpipe;
  auto parse_mutated = [](const std::string& from, const std::string& to) {
    BinBuilder bin;
    std::string json = skinned_json(bin);
    std::size_t at = json.find(from);
    REQUIRE(at != std::string::npos);
    json.replace(at, from.size(), to);
    auto glb = make_glb2(json, bin.data);
    return parse_gltf(glb.data(), glb.size(), "mut.glb");
  };
  REQUIRE(parse_mutated("\"path\":\"translation\"", "\"path\":\"weights\"")
              .file.report.has("AnimationWeightsPathUnsupported"));
  REQUIRE(parse_mutated("\"path\":\"rotation\"", "\"path\":\"color\"")
              .file.report.has("AnimationPathUnsupported"));
  REQUIRE(parse_mutated("\"interpolation\":\"LINEAR\"",
                        "\"interpolation\":\"CUBIC\"")
              .file.report.has("AnimationInterpolationUnsupported"));
  REQUIRE(parse_mutated("\"joints\":[1,2]", "\"joints\":[1,1]")
              .file.report.has("DuplicateSkinJoint"));
  REQUIRE(parse_mutated("\"joints\":[1,2]", "\"joints\":[1,9]")
              .file.report.has("SkinJointOutOfRange"));
  REQUIRE(parse_mutated("\"count\":2,\"type\":\"MAT4\"",
                        "\"count\":1,\"type\":\"MAT4\"")
              .file.report.has("InverseBindCountMismatch"));
  REQUIRE(parse_mutated("\"count\":2,\"type\":\"VEC3\"",
                        "\"count\":1,\"type\":\"VEC3\"")
              .file.report.has("AnimationOutputCountMismatch"));
  REQUIRE(parse_mutated("\"node\":1,\"path\"", "\"node\":9,\"path\"")
              .file.report.has("AnimationNodeOutOfRange"));
  REQUIRE(parse_mutated("\"skin\":0", "\"skin\":3")
              .file.report.has("NodeSkinOutOfRange"));
  // JOINTS_0 without WEIGHTS_0.
  REQUIRE(parse_mutated(",\"WEIGHTS_0\":2", "")
              .file.report.has("SkinAttributesIncomplete"));
}
