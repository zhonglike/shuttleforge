#pragma once

// WEFTFORGE framework: GPU skeletal controlled
// prototype (B20-04, WF-M7-BATCH19-REVIEW-001).
// Implements the B18-04 design
// (docs/design/M7_GPU_SKELETAL_PIPELINE.md) CPU-side:
// Bone Buffer layout (column-major mat4 per joint,
// MAX_JOINTS=128, segment base aligned to 256 B),
// segment allocation with generation-checked release,
// and a shader-math simulation that evaluates LBS from
// the packed bytes exactly as the planned shader would.
// Boundary: NO GPU execution happens here. The
// simulation validates layout/packing/numerics only;
// GPU Bone Buffer upload, Skinning Shader, real-GPU
// behavior/performance remain NOT VERIFIED (gpu_verified=false).

#include <cstddef>
#include <cstdint>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/framework/animation.h"

namespace wf::framework {

inline constexpr std::size_t kBoneBufferMaxJoints = 128;
inline constexpr std::size_t kBoneMatrixBytes = 64;    // mat4
inline constexpr std::size_t kBoneSegmentAlign = 256;  // SSBO offset

// B21-03 ABI freeze (WF-M7-BATCH20-REVIEW-001): the
// packed layout is a versioned contract shared with
// shaders/skinning.comp. Changing any field below is an
// ABI break and must bump kBoneBufferAbiVersion plus the
// shader. Matrix: column-major mat4 of float32, element
// (row, col) at float index col*4+row (GLSL mat4).
// Segment: base offset multiple of kBoneSegmentAlign,
// size align_up(joint_count*kBoneMatrixBytes, align).
inline constexpr std::uint32_t kBoneBufferAbiVersion = 1;
inline constexpr std::size_t kBoneMatrixFloats = 16;
static_assert(kBoneMatrixBytes == kBoneMatrixFloats * sizeof(float));
static_assert(kBoneSegmentAlign % kBoneMatrixBytes == 0);
static_assert(kBoneBufferMaxJoints * kBoneMatrixBytes %
                  kBoneSegmentAlign ==
              0);
struct BoneBufferLayout {
  std::uint32_t abi_version = kBoneBufferAbiVersion;
  std::size_t max_joints = kBoneBufferMaxJoints;
  std::size_t matrix_bytes = kBoneMatrixBytes;
  std::size_t segment_align = kBoneSegmentAlign;
  bool column_major = true;
  bool gpu_verified = false;  // layout contract, not GPU
};
inline BoneBufferLayout bone_buffer_layout() { return {}; }
// Aligned segment size for a joint count (0 if out of
// the 1..MAX_JOINTS contract range).
inline std::size_t bone_segment_bytes(std::size_t joint_count) {
  if (joint_count == 0 || joint_count > kBoneBufferMaxJoints)
    return 0;
  const std::size_t raw = joint_count * kBoneMatrixBytes;
  return (raw + kBoneSegmentAlign - 1) / kBoneSegmentAlign *
         kBoneSegmentAlign;
}

// Packs skin matrices (FK global x inverse-bind, same
// composition as skin_mesh_cpu) column-major:
// element (row, col) at float index col*4+row, the
// GLSL mat4 layout. Named rejection above MAX_JOINTS
// (no truncation), on pose size mismatch, or singular
// bind pose; out untouched on failure.
Status pack_bone_buffer(const Skeleton& skeleton,
                        const std::vector<JointPose>& pose,
                        std::vector<std::uint8_t>* out);

// Segment allocator over a fixed-capacity byte buffer
// (the CPU mirror of the planned SSBO). Handles carry a
// generation; releasing bumps it, so stale handles are
// named rejections, never silent aliasing. Freed
// segments are reused (first fit); capacity exhaustion
// is a named rejection, no partial allocation.
struct BoneSegmentHandle {
  std::size_t offset = 0;
  std::size_t joint_count = 0;
  std::uint64_t generation = 0;
  std::size_t slot = static_cast<std::size_t>(-1);
};

class BoneBufferAllocator {
 public:
  explicit BoneBufferAllocator(std::size_t capacity_bytes);
  Result<BoneSegmentHandle> allocate(std::size_t joint_count);
  Status write(const BoneSegmentHandle& handle,
               const std::vector<std::uint8_t>& packed);
  Status release(const BoneSegmentHandle& handle);
  const std::vector<std::uint8_t>& bytes() const { return buffer_; }
  std::size_t capacity_bytes() const { return buffer_.size(); }
  std::size_t live_segments() const;
  // B21-03 accounting: reserved = aligned bytes held by
  // live slots; carved = high-water end of all slots ever
  // carved (freed slots are first-fit reused, never split
  // or coalesced, so carved only grows to capacity).
  std::size_t live_reserved_bytes() const;
  std::size_t carved_bytes() const;
  std::uint64_t allocations() const { return allocations_; }
  std::uint64_t releases() const { return releases_; }

 private:
  struct Slot {
    std::size_t offset = 0;
    std::size_t size = 0;  // aligned bytes
    std::uint64_t generation = 0;
    bool live = false;
  };
  Status check(const BoneSegmentHandle& handle) const;
  std::vector<std::uint8_t> buffer_;
  std::vector<Slot> slots_;
  std::uint64_t allocations_ = 0;
  std::uint64_t releases_ = 0;
};

// Shader-math simulation: evaluates LBS reading bone
// matrices ONLY from packed column-major bytes at
// segment_offset (as the shader would), weights
// normalized by sum (matching skin_mesh_cpu). B21-03:
// the frozen contract is CPU-prepared weights + shader
// raw sum (normalize_skin_weights +
// skin_mesh_shader_sim_strict / shaders/skinning.comp);
// this renormalizing sim is retained as the batch20
// comparison path. Joint index out
// of range is counted and clamped to 0 per design
// release-build rule, never UB.
struct ShaderSkinResult {
  std::vector<SkinnedVertex> vertices;
  std::int64_t clamped_joints = 0;
  bool gpu_verified = false;  // simulation, not GPU
};
Status skin_mesh_shader_sim(const std::vector<std::uint8_t>& buffer,
                            std::size_t segment_offset,
                            std::size_t joint_count,
                            const SkinMesh& mesh,
                            ShaderSkinResult* out);

// CPU/GPU numeric comparison per design section 4
// criteria (registered before acceptance):
// max position error <= 1e-4 * bounding radius,
// max normal angle <= 0.5 degrees. Here "gpu" side is
// the shader simulation; passing validates packing +
// formula, NOT real GPU hardware.
struct SkinCompareReport {
  double max_position_error = 0.0;
  double bounding_radius = 0.0;
  double position_tolerance = 0.0;
  double max_normal_angle_deg = 0.0;
  bool within_criteria = false;
  bool gpu_verified = false;
};
Status compare_skin_cpu_vs_shader_sim(
    const Skeleton& skeleton, const std::vector<JointPose>& pose,
    const SkinMesh& mesh, SkinCompareReport* out);

// B21-03 weight-normalization contract
// (WF-GPU-SKINNING-WEIGHT-NORMALIZATION-001): the CPU
// prepares weights, the shader does NOT renormalize.
// Input rules mirror SkinMesh::validate: every weight
// finite and >= 0, weight > 0 requires joint >= 0,
// per-vertex sum > 0. Prepared output: weights divided
// by their sum (sum == 1 within float rounding), joints
// and positions unchanged. Named rejection (zero-sum /
// negative / non-finite / positive weight without joint)
// leaves out untouched. This resolves the batch20
// deviation on the contract side only; the debt stays
// OPEN until shader execution + real-hardware evidence.
struct WeightNormReport {
  std::size_t vertices = 0;
  std::size_t renormalized = 0;  // |sum-1| > 1e-6 before
  double max_sum_deviation_before = 0.0;
  bool gpu_verified = false;
};
Status normalize_skin_weights(const SkinMesh& in, SkinMesh* out,
                              WeightNormReport* report);

// Strict shader-math simulation: raw weighted sum with
// NO renormalization, exactly as shaders/skinning.comp
// computes. Prepared input (normalize_skin_weights)
// matches the CPU reference; unprepared input deviates
// by its sum factor and is counted in
// contract_violations (|sum-1| > 1e-3 or sum <= 0;
// zero-sum vertices produce zero position, never UB).
// Simulation only; GPU execution NOT VERIFIED.
struct ShaderSkinStrictResult {
  std::vector<SkinnedVertex> vertices;
  std::int64_t clamped_joints = 0;
  std::int64_t contract_violations = 0;
  bool gpu_verified = false;
};
Status skin_mesh_shader_sim_strict(
    const std::vector<std::uint8_t>& buffer,
    std::size_t segment_offset, std::size_t joint_count,
    const SkinMesh& mesh, ShaderSkinStrictResult* out);

// B22-02 real-execution preparation
// (WF-M7-BATCH21-REVIEW-001): the dispatch contract
// shared by shaders/skinning.comp and any host that
// submits it. Bindings (set 0): 0 = Bones SSBO
// (readonly, ABI v1 segment at a 256 B-aligned offset),
// 1 = VerticesIn SSBO (readonly, 64 B/vertex: position
// vec4, normal vec4, joints ivec4, weights vec4),
// 2 = VerticesOut SSBO (writeonly, 32 B/vertex:
// position vec4, normal vec4). Workgroup size 64;
// groups_x = ceil(vertex_count / 64), bounded by the
// Vulkan minimum maxComputeWorkGroupCount.x = 65535.
// Push constants are exactly 12 bytes. Planning is
// pure CPU validation; executing the plan on lavapipe
// is software-scope evidence only, real-GPU execution
// and performance remain NOT VERIFIED.
inline constexpr std::uint32_t kSkinningWorkgroupSize = 64;
inline constexpr std::uint32_t kSkinningMaxGroupsX = 65535;
inline constexpr std::size_t kSkinningVertexInBytes = 64;
inline constexpr std::size_t kSkinningVertexOutBytes = 32;
struct SkinningPushConstants {
  std::uint32_t bone_offset_mat4 = 0;  // segment_offset / 64
  std::uint32_t joint_count = 0;       // 1..128
  std::uint32_t vertex_count = 0;
};
static_assert(sizeof(SkinningPushConstants) == 12);
struct SkinningDispatchPlan {
  std::uint32_t groups_x = 0;
  SkinningPushConstants push;
  bool gpu_verified = false;  // plan, not execution
};
// Named rejection: vertex_count == 0 or above the
// workgroup-count bound, joint_count outside 1..128,
// segment offset not 256 B aligned.
Result<SkinningDispatchPlan> plan_skinning_dispatch(
    std::size_t vertex_count, std::size_t joint_count,
    std::size_t segment_offset_bytes);

// B22-02 weight anomaly matrix: classify every vertex
// against the frozen contract without mutating the
// mesh. Prepared tolerance is fixed: |sum - 1| <= 1e-6
// (float32 accumulation of <= 4 weights; the same
// threshold normalize_skin_weights reports as
// renormalized). Categories are mutually exclusive,
// checked in order non-finite, negative, positive
// weight without joint, joint index >= joint_count,
// zero-sum, needs-normalize, prepared.
inline constexpr double kSkinWeightSumTolerance = 1e-6;
struct SkinWeightAnomalyReport {
  std::size_t vertices = 0;
  std::size_t prepared = 0;
  std::size_t needs_normalize = 0;
  std::size_t zero_sum = 0;
  std::size_t negative = 0;
  std::size_t non_finite = 0;
  std::size_t positive_without_joint = 0;
  std::size_t joint_out_of_range = 0;
  bool gpu_verified = false;
};
SkinWeightAnomalyReport classify_skin_weights(
    const SkinMesh& mesh, std::size_t joint_count);

// B22-02 CPU/GPU error program: generic comparison of
// a candidate vertex stream (shader simulation or
// dispatched readback) against the CPU reference under
// the pre-registered criteria (position <= 1e-4 *
// bounding radius, normal angle <= 0.5 degrees).
// Size mismatch is a named rejection, out untouched.
// Passing on a software device validates the dispatch
// path in software scope only; gpu_verified stays
// false until real-hardware evidence exists.
Status compare_skinned_vertices(
    const std::vector<SkinnedVertex>& cpu_reference,
    const std::vector<SkinnedVertex>& candidate,
    double bounding_radius, SkinCompareReport* out);

// A2 production preparation entry (2026-12-18,
// WF-GPU-SKINNING-WEIGHT-NORMALIZATION-001): the one
// call a character-screen / GPU-path producer must make
// before strict shader evaluation. normalize_skin_weights
// alone had no production caller and does not know the
// joint count, so joint_out_of_range could reach the
// shader. prepare = SkinMesh::validate(skeleton)
// (finite/>=0/zero-sum/joint range, named rejections)
// + normalize_skin_weights + post-classify assertion
// (every vertex prepared within kSkinWeightSumTolerance).
// Out untouched on any rejection. CPU reference
// skin_mesh_cpu renormalizes per-vertex at evaluation,
// so raw and prepared meshes agree there; the strict
// shader path requires this preparation. Software scope
// only: gpu_verified stays false, debt stays OPEN until
// real-hardware evidence.
struct SkinPrepareReport {
  WeightNormReport norm;
  SkinWeightAnomalyReport after;
  bool gpu_verified = false;
};
Status prepare_skin_weights(const Skeleton& skeleton,
                            const SkinMesh& in, SkinMesh* out,
                            SkinPrepareReport* report);

}  // namespace wf::framework
