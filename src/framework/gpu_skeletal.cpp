// B20-04 GPU skeletal controlled prototype: CPU-side
// Bone Buffer packing/segments + shader-math simulation.
// No GPU execution; see gpu_skeletal.h boundary.
#include "weftforge/framework/gpu_skeletal.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace wf::framework {
namespace {

// Row-major 4x4, column-vector convention (same as
// animation.cpp CPU reference; duplicated small core so
// the verified CPU path stays untouched).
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
AnimQuat normalize_q(AnimQuat q) {
  const float len =
      std::sqrt(q.x*q.x + q.y*q.y + q.z*q.z + q.w*q.w);
  if (len <= 0) return AnimQuat{};
  return {q.x/len, q.y/len, q.z/len, q.w/len};
}
Mat4 from_pose(const JointPose& p) {
  const AnimQuat q = normalize_q(p.rotation);
  const float xx=q.x*q.x, yy=q.y*q.y, zz=q.z*q.z;
  const float xy=q.x*q.y, xz=q.x*q.z, yz=q.y*q.z;
  const float wx=q.w*q.x, wy=q.w*q.y, wz=q.w*q.z;
  Mat4 out;
  out.m[0][0]=(1-2*(yy+zz))*p.scale.x; out.m[0][1]=2*(xy-wz)*p.scale.y;
  out.m[0][2]=2*(xz+wy)*p.scale.z;     out.m[0][3]=p.translation.x;
  out.m[1][0]=2*(xy+wz)*p.scale.x;     out.m[1][1]=(1-2*(xx+zz))*p.scale.y;
  out.m[1][2]=2*(yz-wx)*p.scale.z;     out.m[1][3]=p.translation.y;
  out.m[2][0]=2*(xz-wy)*p.scale.x;     out.m[2][1]=2*(yz+wx)*p.scale.y;
  out.m[2][2]=(1-2*(xx+yy))*p.scale.z; out.m[2][3]=p.translation.z;
  out.m[3][0]=out.m[3][1]=out.m[3][2]=0.0f; out.m[3][3]=1.0f;
  return out;
}
// Inverse via Gauss-Jordan with partial pivot; false if
// singular. (Independent implementation from the CPU
// reference adjugate inverse: agreement between the two
// paths is part of the numeric comparison value.)
bool invert(const Mat4& in, Mat4* out) {
  float a[4][8];
  for (int r = 0; r < 4; ++r)
    for (int c = 0; c < 4; ++c) {
      a[r][c] = in.m[r][c];
      a[r][c+4] = (r == c) ? 1.0f : 0.0f;
    }
  for (int col = 0; col < 4; ++col) {
    int pivot = col;
    for (int r = col+1; r < 4; ++r)
      if (std::fabs(a[r][col]) > std::fabs(a[pivot][col])) pivot = r;
    if (std::fabs(a[pivot][col]) < 1e-12f) return false;
    if (pivot != col)
      for (int c = 0; c < 8; ++c) std::swap(a[pivot][c], a[col][c]);
    const float d = a[col][col];
    for (int c = 0; c < 8; ++c) a[col][c] /= d;
    for (int r = 0; r < 4; ++r) {
      if (r == col) continue;
      const float f = a[r][col];
      for (int c = 0; c < 8; ++c) a[r][c] -= f * a[col][c];
    }
  }
  for (int r = 0; r < 4; ++r)
    for (int c = 0; c < 4; ++c) out->m[r][c] = a[r][c+4];
  return true;
}
std::size_t align_up(std::size_t v, std::size_t a) {
  return (v + a - 1) / a * a;
}
float read_f32(const std::uint8_t* p) {
  float v;
  std::memcpy(&v, p, 4);
  return v;
}
}  // namespace

Status pack_bone_buffer(const Skeleton& skeleton,
                        const std::vector<JointPose>& pose,
                        std::vector<std::uint8_t>* out) {
  if (out == nullptr)
    return make_error(ErrorCode::InvalidArgument,
                      "bone buffer out is null");
  if (auto s = skeleton.validate(); !s) return s;
  const std::size_t n = skeleton.joint_count();
  if (n > kBoneBufferMaxJoints)
    return make_error(ErrorCode::CapacityExceeded,
                      "bone buffer joint count exceeds MAX_JOINTS=128");
  if (pose.size() != n)
    return make_error(ErrorCode::InvalidArgument,
                      "bone buffer pose size != joint count");
  std::vector<Mat4> bind_global(n), pose_global(n);
  std::vector<std::uint8_t> packed(n * kBoneMatrixBytes);
  for (std::size_t i = 0; i < n; ++i) {
    const std::int32_t parent = skeleton.parents[i];
    const Mat4 lb = from_pose(skeleton.bind_pose[i]);
    const Mat4 lp = from_pose(pose[i]);
    bind_global[i] = parent < 0 ? lb : mul(bind_global[parent], lb);
    pose_global[i] = parent < 0 ? lp : mul(pose_global[parent], lp);
    Mat4 inv_bind;
    if (!invert(bind_global[i], &inv_bind))
      return make_error(ErrorCode::InvalidArgument,
                        "bone buffer bind pose singular at joint " +
                            skeleton.joint_names[i]);
    const Mat4 skin = mul(pose_global[i], inv_bind);
    // Column-major packing (GLSL mat4 layout).
    float* dst = reinterpret_cast<float*>(
        packed.data() + i * kBoneMatrixBytes);
    for (int c = 0; c < 4; ++c)
      for (int r = 0; r < 4; ++r) dst[c*4+r] = skin.m[r][c];
  }
  *out = std::move(packed);
  return Status{};
}

BoneBufferAllocator::BoneBufferAllocator(std::size_t capacity_bytes)
    : buffer_(capacity_bytes, 0) {}

Result<BoneSegmentHandle> BoneBufferAllocator::allocate(
    std::size_t joint_count) {
  if (joint_count == 0 || joint_count > kBoneBufferMaxJoints)
    return make_error(ErrorCode::CapacityExceeded,
                      "bone segment joint count out of range 1..128");
  const std::size_t size =
      align_up(joint_count * kBoneMatrixBytes, kBoneSegmentAlign);
  // First-fit reuse of a freed slot of sufficient size.
  for (std::size_t i = 0; i < slots_.size(); ++i) {
    if (!slots_[i].live && slots_[i].size >= size) {
      slots_[i].live = true;
      ++allocations_;
      return BoneSegmentHandle{slots_[i].offset, joint_count,
                               slots_[i].generation, i};
    }
  }
  std::size_t end = 0;
  for (const Slot& s : slots_) end = std::max(end, s.offset + s.size);
  if (end + size > buffer_.size())
    return make_error(ErrorCode::CapacityExceeded,
                      "bone buffer capacity exhausted");
  Slot slot;
  slot.offset = end;
  slot.size = size;
  slot.live = true;
  slots_.push_back(slot);
  ++allocations_;
  return BoneSegmentHandle{end, joint_count, 0, slots_.size() - 1};
}

Status BoneBufferAllocator::check(
    const BoneSegmentHandle& handle) const {
  if (handle.slot >= slots_.size() || !slots_[handle.slot].live ||
      slots_[handle.slot].generation != handle.generation ||
      slots_[handle.slot].offset != handle.offset)
    return make_error(ErrorCode::InvalidArgument,
                      "bone segment handle stale or released");
  return Status{};
}

Status BoneBufferAllocator::write(
    const BoneSegmentHandle& handle,
    const std::vector<std::uint8_t>& packed) {
  if (auto s = check(handle); !s) return s;
  if (packed.size() != handle.joint_count * kBoneMatrixBytes)
    return make_error(ErrorCode::InvalidArgument,
                      "bone segment write size mismatch");
  std::memcpy(buffer_.data() + handle.offset, packed.data(),
              packed.size());
  return Status{};
}

Status BoneBufferAllocator::release(
    const BoneSegmentHandle& handle) {
  if (auto s = check(handle); !s) return s;
  slots_[handle.slot].live = false;
  ++slots_[handle.slot].generation;  // stale handles rejected
  ++releases_;
  return Status{};
}

std::size_t BoneBufferAllocator::live_segments() const {
  std::size_t n = 0;
  for (const Slot& s : slots_) n += s.live ? 1 : 0;
  return n;
}

std::size_t BoneBufferAllocator::live_reserved_bytes() const {
  std::size_t n = 0;
  for (const Slot& s : slots_) n += s.live ? s.size : 0;
  return n;
}

std::size_t BoneBufferAllocator::carved_bytes() const {
  std::size_t end = 0;
  for (const Slot& s : slots_) end = std::max(end, s.offset + s.size);
  return end;
}

namespace {
// Shared LBS core. renormalize=true is the batch20
// comparison path (weights divided by sum, zero-sum
// named rejection). renormalize=false is the B21-03
// strict contract path (raw sum as the shader computes;
// contract violations counted, zero-sum yields zero
// position, never UB).
Status skin_sim_impl(const std::vector<std::uint8_t>& buffer,
                     std::size_t segment_offset,
                     std::size_t joint_count, const SkinMesh& mesh,
                     bool renormalize,
                     std::vector<SkinnedVertex>* vertices,
                     std::int64_t* clamped_joints,
                     std::int64_t* contract_violations) {
  if (joint_count == 0 || joint_count > kBoneBufferMaxJoints ||
      segment_offset + joint_count * kBoneMatrixBytes > buffer.size())
    return make_error(ErrorCode::InvalidArgument,
                      "shader sim segment out of buffer range");
  std::vector<SkinnedVertex> result_vertices;
  result_vertices.reserve(mesh.vertices.size());
  std::int64_t clamped = 0;
  std::int64_t violations = 0;
  for (const SkinVertex& v : mesh.vertices) {
    float sum = 0.0f;
    for (int k = 0; k < 4; ++k) sum += v.weights[k];
    if (renormalize &&
        (!(sum > 0.0f) || !std::isfinite(sum)))
      return make_error(ErrorCode::InvalidArgument,
                        "shader sim vertex weights sum to zero");
    if (!renormalize &&
        (!std::isfinite(sum) || std::fabs(sum - 1.0f) > 1e-3f))
      ++violations;
    AnimVec3 pos{0, 0, 0}, nrm{0, 0, 0};
    for (int k = 0; k < 4; ++k) {
      if (v.weights[k] <= 0.0f) continue;
      std::int32_t j = v.joints[k];
      if (j < 0 || j >= static_cast<std::int32_t>(joint_count)) {
        j = 0;  // design release-build clamp + count
        ++clamped;
      }
      const std::uint8_t* base =
          buffer.data() + segment_offset +
          static_cast<std::size_t>(j) * kBoneMatrixBytes;
      // Column-major: column c starts at float c*4.
      auto e = [&](int r, int c) {
        return read_f32(base + (c * 4 + r) * 4);
      };
      const float w = renormalize ? v.weights[k] / sum
                                  : v.weights[k];
      pos.x += w * (e(0,0)*v.position.x + e(0,1)*v.position.y +
                    e(0,2)*v.position.z + e(0,3));
      pos.y += w * (e(1,0)*v.position.x + e(1,1)*v.position.y +
                    e(1,2)*v.position.z + e(1,3));
      pos.z += w * (e(2,0)*v.position.x + e(2,1)*v.position.y +
                    e(2,2)*v.position.z + e(2,3));
      nrm.x += w * (e(0,0)*v.normal.x + e(0,1)*v.normal.y +
                    e(0,2)*v.normal.z);
      nrm.y += w * (e(1,0)*v.normal.x + e(1,1)*v.normal.y +
                    e(1,2)*v.normal.z);
      nrm.z += w * (e(2,0)*v.normal.x + e(2,1)*v.normal.y +
                    e(2,2)*v.normal.z);
    }
    const float len =
        std::sqrt(nrm.x*nrm.x + nrm.y*nrm.y + nrm.z*nrm.z);
    if (len > 1e-12f) { nrm.x /= len; nrm.y /= len; nrm.z /= len; }
    result_vertices.push_back({pos, nrm});
  }
  *vertices = std::move(result_vertices);
  *clamped_joints = clamped;
  *contract_violations = violations;
  return Status{};
}
}  // namespace

Status skin_mesh_shader_sim(const std::vector<std::uint8_t>& buffer,
                            std::size_t segment_offset,
                            std::size_t joint_count,
                            const SkinMesh& mesh,
                            ShaderSkinResult* out) {
  if (out == nullptr)
    return make_error(ErrorCode::InvalidArgument,
                      "shader sim out is null");
  ShaderSkinResult result;
  std::int64_t violations = 0;
  if (auto s = skin_sim_impl(buffer, segment_offset, joint_count,
                             mesh, true, &result.vertices,
                             &result.clamped_joints, &violations);
      !s)
    return s;
  *out = std::move(result);
  return Status{};
}

Status skin_mesh_shader_sim_strict(
    const std::vector<std::uint8_t>& buffer,
    std::size_t segment_offset, std::size_t joint_count,
    const SkinMesh& mesh, ShaderSkinStrictResult* out) {
  if (out == nullptr)
    return make_error(ErrorCode::InvalidArgument,
                      "shader sim strict out is null");
  ShaderSkinStrictResult result;
  if (auto s = skin_sim_impl(buffer, segment_offset, joint_count,
                             mesh, false, &result.vertices,
                             &result.clamped_joints,
                             &result.contract_violations);
      !s)
    return s;
  *out = std::move(result);
  return Status{};
}

Status normalize_skin_weights(const SkinMesh& in, SkinMesh* out,
                              WeightNormReport* report) {
  if (out == nullptr)
    return make_error(ErrorCode::InvalidArgument,
                      "normalize skin weights out is null");
  // A2 (2026-12-18): empty mesh is a named rejection,
  // matching SkinMesh::validate (previously accepted).
  if (in.vertices.empty())
    return make_error(ErrorCode::InvalidArgument,
                      "skin mesh has no vertices");
  SkinMesh prepared = in;
  WeightNormReport rep;
  rep.vertices = in.vertices.size();
  for (std::size_t i = 0; i < in.vertices.size(); ++i) {
    const SkinVertex& v = in.vertices[i];
    // A2: accumulate/divide in double so finite huge
    // weights (e.g. 3e38 + 3e38, float sum = inf) still
    // normalize correctly instead of a misleading
    // "sum to zero" rejection; tiny subnormal sums keep
    // full precision too.
    double sum = 0.0;
    for (int k = 0; k < 4; ++k) {
      if (!std::isfinite(v.weights[k]) || v.weights[k] < 0.0f)
        return make_error(
            ErrorCode::InvalidArgument,
            "skin weight must be finite and >= 0 (vertex " +
                std::to_string(i) + ")");
      if (v.weights[k] > 0.0f && v.joints[k] < 0)
        return make_error(
            ErrorCode::InvalidArgument,
            "positive skin weight without joint (vertex " +
                std::to_string(i) + ")");
      sum += double(v.weights[k]);
    }
    if (!(sum > 0.0))
      return make_error(ErrorCode::InvalidArgument,
                        "skin vertex weights sum to zero (vertex " +
                            std::to_string(i) + ")");
    const double deviation = std::fabs(sum - 1.0);
    rep.max_sum_deviation_before =
        std::max(rep.max_sum_deviation_before, deviation);
    if (deviation > 1e-6) ++rep.renormalized;
    for (int k = 0; k < 4; ++k)
      prepared.vertices[i].weights[k] =
          static_cast<float>(double(v.weights[k]) / sum);
  }
  *out = std::move(prepared);
  if (report != nullptr) *report = rep;
  return Status{};
}

Status compare_skin_cpu_vs_shader_sim(
    const Skeleton& skeleton, const std::vector<JointPose>& pose,
    const SkinMesh& mesh, SkinCompareReport* out) {
  if (out == nullptr)
    return make_error(ErrorCode::InvalidArgument,
                      "skin compare out is null");
  std::vector<SkinnedVertex> cpu;
  if (auto s = skin_mesh_cpu(skeleton, pose, mesh, &cpu); !s)
    return s;
  std::vector<std::uint8_t> packed;
  if (auto s = pack_bone_buffer(skeleton, pose, &packed); !s)
    return s;
  ShaderSkinResult sim;
  if (auto s = skin_mesh_shader_sim(packed, 0, skeleton.joint_count(),
                                    mesh, &sim);
      !s)
    return s;
  SkinCompareReport report;
  for (const SkinVertex& v : mesh.vertices) {
    const double r = std::sqrt(
        double(v.position.x)*v.position.x +
        double(v.position.y)*v.position.y +
        double(v.position.z)*v.position.z);
    report.bounding_radius = std::max(report.bounding_radius, r);
  }
  for (std::size_t i = 0; i < cpu.size(); ++i) {
    const double dx = double(cpu[i].position.x) - sim.vertices[i].position.x;
    const double dy = double(cpu[i].position.y) - sim.vertices[i].position.y;
    const double dz = double(cpu[i].position.z) - sim.vertices[i].position.z;
    report.max_position_error = std::max(
        report.max_position_error, std::sqrt(dx*dx + dy*dy + dz*dz));
    double dot = double(cpu[i].normal.x)*sim.vertices[i].normal.x +
                 double(cpu[i].normal.y)*sim.vertices[i].normal.y +
                 double(cpu[i].normal.z)*sim.vertices[i].normal.z;
    dot = std::clamp(dot, -1.0, 1.0);
    report.max_normal_angle_deg = std::max(
        report.max_normal_angle_deg,
        std::acos(dot) * 180.0 / 3.141592653589793);
  }
  report.position_tolerance = 1e-4 * report.bounding_radius;
  report.within_criteria =
      report.max_position_error <= report.position_tolerance &&
      report.max_normal_angle_deg <= 0.5;
  *out = report;
  return Status{};
}

Result<SkinningDispatchPlan> plan_skinning_dispatch(
    std::size_t vertex_count, std::size_t joint_count,
    std::size_t segment_offset_bytes) {
  if (vertex_count == 0)
    return make_error(ErrorCode::InvalidArgument,
                      "skinning dispatch: vertex_count == 0");
  if (joint_count == 0 || joint_count > kBoneBufferMaxJoints)
    return make_error(ErrorCode::InvalidArgument,
                      "skinning dispatch: joint_count outside 1..128");
  if (segment_offset_bytes % kBoneSegmentAlign != 0)
    return make_error(ErrorCode::InvalidArgument,
                      "skinning dispatch: segment offset not 256B aligned");
  const std::size_t groups =
      (vertex_count + kSkinningWorkgroupSize - 1) /
      kSkinningWorkgroupSize;
  if (groups > kSkinningMaxGroupsX)
    return make_error(ErrorCode::CapacityExceeded,
                      "skinning dispatch: groups_x exceeds 65535 bound");
  SkinningDispatchPlan plan;
  plan.groups_x = static_cast<std::uint32_t>(groups);
  plan.push.bone_offset_mat4 =
      static_cast<std::uint32_t>(segment_offset_bytes / kBoneMatrixBytes);
  plan.push.joint_count = static_cast<std::uint32_t>(joint_count);
  plan.push.vertex_count = static_cast<std::uint32_t>(vertex_count);
  return plan;
}

SkinWeightAnomalyReport classify_skin_weights(
    const SkinMesh& mesh, std::size_t joint_count) {
  SkinWeightAnomalyReport report;
  report.vertices = mesh.vertices.size();
  for (const SkinVertex& v : mesh.vertices) {
    bool non_finite = false, negative = false;
    bool no_joint = false, out_of_range = false;
    double sum = 0.0;
    for (int k = 0; k < 4; ++k) {
      const float w = v.weights[k];
      if (!std::isfinite(w)) non_finite = true;
      if (w < 0.0f) negative = true;
      if (w > 0.0f && v.joints[k] < 0) no_joint = true;
      if (w > 0.0f && v.joints[k] >= 0 &&
          static_cast<std::size_t>(v.joints[k]) >= joint_count)
        out_of_range = true;
      sum += w;
    }
    if (non_finite) ++report.non_finite;
    else if (negative) ++report.negative;
    else if (no_joint) ++report.positive_without_joint;
    else if (out_of_range) ++report.joint_out_of_range;
    else if (sum <= 0.0) ++report.zero_sum;
    else if (std::abs(sum - 1.0) > kSkinWeightSumTolerance)
      ++report.needs_normalize;
    else ++report.prepared;
  }
  return report;
}

Status compare_skinned_vertices(
    const std::vector<SkinnedVertex>& cpu_reference,
    const std::vector<SkinnedVertex>& candidate,
    double bounding_radius, SkinCompareReport* out) {
  if (out == nullptr || cpu_reference.size() != candidate.size() ||
      !(bounding_radius > 0.0) || !std::isfinite(bounding_radius))
    return make_error(ErrorCode::InvalidArgument,
                      "compare_skinned_vertices: size/radius mismatch");
  SkinCompareReport report;
  report.bounding_radius = bounding_radius;
  for (std::size_t i = 0; i < cpu_reference.size(); ++i) {
    const double dx = double(cpu_reference[i].position.x) -
                      candidate[i].position.x;
    const double dy = double(cpu_reference[i].position.y) -
                      candidate[i].position.y;
    const double dz = double(cpu_reference[i].position.z) -
                      candidate[i].position.z;
    report.max_position_error = std::max(
        report.max_position_error, std::sqrt(dx*dx + dy*dy + dz*dz));
    double dot = double(cpu_reference[i].normal.x) *
                     candidate[i].normal.x +
                 double(cpu_reference[i].normal.y) *
                     candidate[i].normal.y +
                 double(cpu_reference[i].normal.z) *
                     candidate[i].normal.z;
    dot = std::clamp(dot, -1.0, 1.0);
    report.max_normal_angle_deg = std::max(
        report.max_normal_angle_deg,
        std::acos(dot) * 180.0 / 3.141592653589793);
  }
  report.position_tolerance = 1e-4 * report.bounding_radius;
  report.within_criteria =
      report.max_position_error <= report.position_tolerance &&
      report.max_normal_angle_deg <= 0.5;
  *out = report;
  return Status{};
}

Status prepare_skin_weights(const Skeleton& skeleton,
                            const SkinMesh& in, SkinMesh* out,
                            SkinPrepareReport* report) {
  if (out == nullptr)
    return make_error(ErrorCode::InvalidArgument,
                      "prepare skin weights out is null");
  if (auto s = in.validate(skeleton); !s) return s;
  SkinMesh prepared;
  SkinPrepareReport rep;
  if (auto s = normalize_skin_weights(in, &prepared, &rep.norm); !s)
    return s;
  rep.after = classify_skin_weights(prepared, skeleton.joint_count());
  if (rep.after.prepared != rep.after.vertices)
    return make_error(
        ErrorCode::InvalidArgument,
        "prepared skin weights failed post-classify assertion");
  *out = std::move(prepared);
  if (report != nullptr) *report = rep;
  return Status{};
}

}  // namespace wf::framework
