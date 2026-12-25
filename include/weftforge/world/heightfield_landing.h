#pragma once

// WEFTFORGE world: heightfield landing provider (WF-WORLD-001
// Phase C; stage verdict docs/reviews/WORLD_001_B_STAGE_VERDICT.md).
//
// GroundOnly determination from real ChunkContent::height_grid
// data (17x17 samples per 500 m chunk, bilinear interpolation).
// GroundOnly proves ground support only: object overlap, capsule
// legality, and obstacle absence are NOT checked (that is the
// WF-M5-004+ physics provider, grade PhysicsValidated). Details
// and grade names never claim more than ground support.
//
// Failure handling is named and honest: unloaded chunks, missing
// content, malformed grids, and non-finite heights produce
// grade Unknown with a machine-readable detail prefix
// ("ground_data_unavailable:", "ground_data_invalid:",
// "ground_support_rejected:", "ground_search_exhausted:").

#include <cstddef>
#include <string>

#include "weftforge/core/result.h"
#include "weftforge/world/partition.h"
#include "weftforge/world/teleport_service.h"

namespace wf::world {

struct HeightfieldLandingConfig {
  // Maximum ground slope (rise/run) accepted as support.
  double max_ground_slope = 0.75;
  // Added to the ground height to form the landing Y.
  double landing_clearance_m = 0.0;
  // FindSafeLanding candidate ring spacing (meters).
  double search_step_m = 2.5;
  // Hard cap on search candidates (deterministic ring order).
  std::size_t max_search_candidates = 256;
};

struct GroundSupportResult {
  bool supported = false;
  double ground_height_m = 0.0;
  double slope = 0.0;  // rise/run at the sampled point
  std::string detail;  // determination basis (never claims more
                       // than ground support)
};

class HeightfieldLandingProvider final : public ILandingSafetyProvider {
 public:
  HeightfieldLandingProvider(const WorldPartition& partition,
                             HeightfieldLandingConfig config = {});

  // ILandingSafetyProvider: RejectIfUnsafe assesses the exact
  // destination; FindSafeLanding searches deterministically
  // (center, then rings by increasing radius, 8 directions per
  // ring) within the request search radius and the request's
  // required-chunk set. CallerAcceptsRisk is reported as such.
  LandingAssessment assess(const TeleportRequest& request,
                           const WorldPosition& destination) override;

  // Bilinear ground height at a position. Named failures:
  // Unavailable (chunk not Loaded / no resident content),
  // ParseError (malformed grid / non-finite height),
  // InvalidArgument (invalid provider config / position).
  Result<double> ground_height(const WorldPosition& position) const;

  // Ground support at a position for a footprint radius: center
  // slope plus footprint-ring samples must all have valid ground
  // data within the slope limit.
  GroundSupportResult assess_ground(const WorldPosition& position,
                                    double footprint_radius_m) const;

  const HeightfieldLandingConfig& config() const { return config_; }

 private:
  struct Sample {
    double height_m = 0.0;
    double slope = 0.0;
  };
  Result<Sample> sample_ground(const WorldPosition& position) const;
  bool config_valid(std::string& why) const;

  const WorldPartition& partition_;
  HeightfieldLandingConfig config_;
};

}  // namespace wf::world
