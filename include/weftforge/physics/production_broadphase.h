#pragma once

// WEFTFORGE physics: production broadphase + spatial query index
// (WF-M5-003 implementation phase, ADR-0012 sections 4, 5, 7, 9,
// 12; design doc docs/design/M5_003_BROADPHASE_DESIGN.md).
//
// Structure (benchmark-selected, design-review approved):
// per-region static AABB tree (zero fat margin, bulk-built,
// rebuilt on static-set change) + per-region dynamic AABB tree
// (per-body fat margins, incremental insert/update/remove) +
// separate unbounded Plane list + shared-registration unique pair
// ownership.
//
// Generation contract: build() constructs a candidate generation
// without publishing; generate_pairs() completes it (ownership +
// eligibility + tight filtering during generation), validates it,
// and atomically publishes it. Queries always read one completely
// published immutable generation and record which generation they
// read. Build failure, cancellation, validation failure, or
// CapacityExceeded never publishes a half-updated structure and
// never exposes an incomplete pair set.
//
// Broadphase output is candidacy only: emitted pairs are eligible
// tight-AABB-overlap candidates for WF-M5-004 narrowphase. No
// contact or dynamics capability is claimed here.

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <vector>

#include "weftforge/core/job_system.h"
#include "weftforge/core/result.h"
#include "weftforge/physics/broadphase.h"
#include "weftforge/physics/spatial_query.h"

namespace wf::physics {

class ProductionBroadphaseIndex final : public BroadphaseIndex, public SpatialQueryIndex {
 public:
  ProductionBroadphaseIndex();
  ~ProductionBroadphaseIndex() override;

  ProductionBroadphaseIndex(const ProductionBroadphaseIndex&) = delete;
  ProductionBroadphaseIndex& operator=(const ProductionBroadphaseIndex&) = delete;

  // Parallel generation uses the given JobSystem when non-null.
  // set_worker_count(n) with n > 1 and no external JobSystem
  // creates an internal one. Results are identical for any worker
  // count; only timing changes.
  void set_job_system(JobSystem* job_system);
  void set_worker_count(std::uint32_t workers);
  std::uint32_t worker_count() const;

  // Shape resolution for ShapeCandidateQuery. PhysicsWorld wires
  // this to its ShapeRegistry. Without a resolver, shape queries
  // fail with Unavailable.
  using ShapeResolver =
      std::function<Result<std::shared_ptr<const CookedShape>>(ShapeHandle)>;
  void set_shape_resolver(ShapeResolver resolver);

  // Cooperative cancellation of the next candidate build/generate.
  // A cancelled build publishes nothing; the flag clears itself.
  void request_build_cancellation();
  void clear_build_cancellation();

  // BroadphaseIndex: candidate construction + publish step.
  Status build(const BroadphaseInputSnapshot& snapshot,
               const BroadphaseConfig& config) override;
  Result<std::vector<BroadphasePair>> generate_pairs(
      const BroadphaseFilterContext& context) override;

  // Convenience: build + generate + publish in one call.
  Result<std::vector<BroadphasePair>> build_generation(
      const BroadphaseInputSnapshot& snapshot, const BroadphaseConfig& config,
      const BroadphaseFilterContext& context);

  // Published generation accessors.
  BroadphaseGenerationInfo generation_info() const;
  std::vector<BroadphasePair> published_pairs() const;
  BroadphaseMetrics metrics() const override;
  BroadphaseCapacityReport last_capacity_report() const;
  Status last_build_status() const;

  // SpatialQueryIndex: all read the published generation.
  Result<SpatialQueryResult> query_aabb(const AabbQuery& query) const override;
  Result<SpatialQueryResult> query_overlap(const OverlapQuery& query) const override;
  Result<SpatialQueryResult> query_sphere(const SphereQuery& query) const override;
  Result<SpatialQueryResult> query_ray_candidates(
      const RayCandidateQuery& query) const override;
  Result<SpatialQueryResult> query_shape_candidates(
      const ShapeCandidateQuery& query) const override;

  // Resets to the initial empty generation (world shutdown).
  void reset();

 private:
  struct Generation;
  struct Candidate;

  std::shared_ptr<const Generation> published_generation() const;
  Status build_candidate(const BroadphaseInputSnapshot& snapshot,
                         const BroadphaseConfig& config);
  Result<std::vector<BroadphasePair>> complete_candidate(
      const BroadphaseFilterContext& context);
  void record_failure(const Error& error, const BroadphaseCapacityReport* capacity);
  JobSystem* active_job_system() const;

  mutable std::mutex mutex_;
  std::shared_ptr<const Generation> published_;
  std::unique_ptr<Candidate> candidate_;
  std::uint64_t next_generation_id_ = 1;
  BroadphaseCapacityReport last_capacity_;
  Status last_status_ = ok_status();
  std::uint64_t peak_candidate_pairs_ = 0;
  std::uint64_t capacity_exceeded_count_ = 0;
  std::uint64_t generation_failures_ = 0;

  JobSystem* job_system_ = nullptr;
  std::uint32_t requested_workers_ = 1;
  mutable std::unique_ptr<JobSystem> internal_jobs_;
  mutable std::mutex jobs_mutex_;

  ShapeResolver shape_resolver_;
  std::atomic<bool> cancel_requested_{false};

  // Query observability (mutable: queries are const).
  mutable std::atomic<std::uint64_t> query_count_{0};
  mutable std::atomic<std::uint64_t> query_screened_{0};
  mutable std::atomic<std::uint64_t> query_node_visits_{0};
  mutable std::mutex query_time_mutex_;
  mutable double query_ms_total_ = 0.0;
};

}  // namespace wf::physics
