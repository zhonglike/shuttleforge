// Teleport pure-logic tests (WF-WORLD-001): state machine
// transition table, request validation rejection paths,
// velocity/footprint resolution, destination chunk-set
// computation, landing-grade naming. Service-runtime behavior is
// covered by test_teleport_service.cpp.

#include <cmath>
#include <limits>

#include "catch_amalgamated.hpp"
#include "weftforge/world/teleport.h"

using namespace wf::world;
using wf::Quat;
using wf::Vec3;

namespace {

TeleportRequest valid_request() {
  TeleportRequest request;
  request.actor = WorldObjectId{7, 42};
  request.destination = WorldPosition{1250.0, 3.0, -750.0};
  request.target_orientation = Quat::identity();
  request.velocity_policy = VelocityPolicyKind::ClearVelocity;
  request.footprint.radius_m = 1.0;
  request.timeout_seconds = 30.0;
  request.landing_policy = LandingPolicyKind::RejectIfUnsafe;
  request.landing_search_radius_m = 2.0;
  request.source = "test";
  return request;
}

}  // namespace

TEST_CASE("teleport state machine accepts the legal lifecycle", "[unit][teleport]") {
  TeleportState state = TeleportState::Requested;
  REQUIRE(apply_transition(state, TeleportState::PreparingDestination).ok());
  REQUIRE(state == TeleportState::PreparingDestination);
  REQUIRE(apply_transition(state, TeleportState::WaitingForStreaming).ok());
  REQUIRE(apply_transition(state, TeleportState::QueuedForCommit).ok());
  REQUIRE(apply_transition(state, TeleportState::Completed).ok());
  REQUIRE(is_terminal(state));

  // Destination already resident: PreparingDestination may queue
  // directly without a waiting phase.
  TeleportState fast = TeleportState::Requested;
  REQUIRE(apply_transition(fast, TeleportState::PreparingDestination).ok());
  REQUIRE(apply_transition(fast, TeleportState::QueuedForCommit).ok());
  REQUIRE(apply_transition(fast, TeleportState::Completed).ok());
}

TEST_CASE("teleport state machine allows failure and cancel from every live state",
          "[unit][teleport]") {
  const TeleportState live[] = {TeleportState::Requested,
                                TeleportState::PreparingDestination,
                                TeleportState::WaitingForStreaming,
                                TeleportState::QueuedForCommit};
  for (const TeleportState from : live) {
    REQUIRE(is_valid_transition(from, TeleportState::Failed));
    REQUIRE(is_valid_transition(from, TeleportState::Cancelled));
    REQUIRE_FALSE(is_terminal(from));
  }
}

TEST_CASE("teleport state machine rejects illegal transitions without mutating",
          "[unit][teleport]") {
  // No skipping the preparation/commit stages.
  TeleportState state = TeleportState::Requested;
  const auto skipped = apply_transition(state, TeleportState::Completed);
  REQUIRE_FALSE(skipped.ok());
  REQUIRE(skipped.error().code == wf::ErrorCode::InvalidArgument);
  REQUIRE(state == TeleportState::Requested);
  REQUIRE_FALSE(is_valid_transition(TeleportState::Requested,
                                    TeleportState::WaitingForStreaming));
  REQUIRE_FALSE(is_valid_transition(TeleportState::WaitingForStreaming,
                                    TeleportState::Completed));
  // QueuedForCommit may fall back to WaitingForStreaming when the
  // commit-time readiness recheck finds a required chunk unloaded
  // (design §5 step 1).
  REQUIRE(is_valid_transition(TeleportState::QueuedForCommit,
                              TeleportState::WaitingForStreaming));

  // Terminal states have no outgoing transitions, not even to
  // another terminal state.
  const TeleportState terminal[] = {TeleportState::Completed, TeleportState::Failed,
                                    TeleportState::Cancelled};
  const TeleportState all[] = {TeleportState::Requested,
                               TeleportState::PreparingDestination,
                               TeleportState::WaitingForStreaming,
                               TeleportState::QueuedForCommit,
                               TeleportState::Completed, TeleportState::Failed,
                               TeleportState::Cancelled};
  for (const TeleportState from : terminal) {
    REQUIRE(is_terminal(from));
    for (const TeleportState to : all) {
      REQUIRE_FALSE(is_valid_transition(from, to));
    }
  }
}

TEST_CASE("teleport request validation accepts a well-formed request",
          "[unit][teleport]") {
  const TeleportValidationContext context{true};
  REQUIRE(validate_teleport_request(valid_request(), context).ok());

  TeleportRequest set_velocity = valid_request();
  set_velocity.velocity_policy = VelocityPolicyKind::SetVelocity;
  set_velocity.set_velocity = Vec3{1.0f, 2.0f, 3.0f};
  REQUIRE(validate_teleport_request(set_velocity, context).ok());
}

TEST_CASE("teleport request validation rejects malformed requests by name",
          "[unit][teleport]") {
  const TeleportValidationContext exists{true};
  const TeleportValidationContext missing{false};
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();

  SECTION("missing actor is NotFound") {
    const auto status = validate_teleport_request(valid_request(), missing);
    REQUIRE_FALSE(status.ok());
    REQUIRE(status.error().code == wf::ErrorCode::NotFound);
  }
  SECTION("invalid actor id") {
    TeleportRequest request = valid_request();
    request.actor = kInvalidWorldObjectId;
    const auto status = validate_teleport_request(request, exists);
    REQUIRE_FALSE(status.ok());
    REQUIRE(status.error().code == wf::ErrorCode::InvalidArgument);
  }
  SECTION("non-finite destination") {
    for (const double bad : {nan, inf, -inf}) {
      TeleportRequest request = valid_request();
      request.destination.x = bad;
      REQUIRE_FALSE(validate_teleport_request(request, exists).ok());
    }
  }
  SECTION("negative or non-finite explicit footprint") {
    TeleportRequest request = valid_request();
    request.footprint.radius_m = -0.5;
    REQUIRE_FALSE(validate_teleport_request(request, exists).ok());
    request.footprint.radius_m = nan;
    REQUIRE_FALSE(validate_teleport_request(request, exists).ok());
    request.footprint.radius_m = inf;
    REQUIRE_FALSE(validate_teleport_request(request, exists).ok());
  }
  SECTION("absent footprint and explicit zero footprint are valid") {
    TeleportRequest request = valid_request();
    request.footprint.radius_m.reset();
    REQUIRE(validate_teleport_request(request, exists).ok());
    request.footprint.radius_m = 0.0;  // explicit point footprint
    REQUIRE(validate_teleport_request(request, exists).ok());
  }
  SECTION("non-positive or non-finite timeout") {
    for (const double bad : {0.0, -1.0, nan, inf}) {
      TeleportRequest request = valid_request();
      request.timeout_seconds = bad;
      REQUIRE_FALSE(validate_teleport_request(request, exists).ok());
    }
  }
  SECTION("non-finite set velocity") {
    TeleportRequest request = valid_request();
    request.velocity_policy = VelocityPolicyKind::SetVelocity;
    request.set_velocity.y = std::numeric_limits<float>::quiet_NaN();
    REQUIRE_FALSE(validate_teleport_request(request, exists).ok());
  }
  SECTION("non-unit or non-finite orientation") {
    TeleportRequest request = valid_request();
    request.target_orientation = Quat{0.0f, 0.0f, 0.0f, 2.0f};
    REQUIRE_FALSE(validate_teleport_request(request, exists).ok());
    request.target_orientation = Quat{0.0f, 0.0f, 0.0f, 0.0f};
    REQUIRE_FALSE(validate_teleport_request(request, exists).ok());
    request.target_orientation =
        Quat{std::numeric_limits<float>::infinity(), 0.0f, 0.0f, 1.0f};
    REQUIRE_FALSE(validate_teleport_request(request, exists).ok());
    // A genuine rotation passes.
    request.target_orientation =
        Quat::from_axis_angle(Vec3{0.0f, 1.0f, 0.0f}, 1.0f);
    REQUIRE(validate_teleport_request(request, exists).ok());
  }
  SECTION("negative landing search radius") {
    TeleportRequest request = valid_request();
    request.landing_search_radius_m = -1.0;
    REQUIRE_FALSE(validate_teleport_request(request, exists).ok());
  }
}

TEST_CASE("teleport footprint resolution honors Optional semantics",
          "[unit][teleport]") {
  FootprintSource source = FootprintSource::Explicit;

  // Explicit value wins, including explicit 0.0 (point footprint).
  TeleportFootprint explicit_zero;
  explicit_zero.radius_m = 0.0;
  REQUIRE(resolve_footprint(explicit_zero, 3.0, source) == 0.0);
  REQUIRE(source == FootprintSource::Explicit);
  TeleportFootprint explicit_value;
  explicit_value.radius_m = 12.5;
  REQUIRE(resolve_footprint(explicit_value, 3.0, source) == 12.5);
  REQUIRE(source == FootprintSource::Explicit);

  // Absent: adapter default (Phase D+) when provided.
  TeleportFootprint absent;
  REQUIRE(resolve_footprint(absent, 3.0, source) == 3.0);
  REQUIRE(source == FootprintSource::AdapterDefault);

  // Absent with no adapter: Phase B/C rule 0.0, honestly labeled.
  REQUIRE(resolve_footprint(absent, std::nullopt, source) == 0.0);
  REQUIRE(source == FootprintSource::PhaseBCDefault);

  // A malformed adapter default never wins over the B/C rule.
  REQUIRE(resolve_footprint(absent, -1.0, source) == 0.0);
  REQUIRE(source == FootprintSource::PhaseBCDefault);
  REQUIRE(resolve_footprint(absent, std::numeric_limits<double>::quiet_NaN(),
                            source) == 0.0);
  REQUIRE(source == FootprintSource::PhaseBCDefault);
}

TEST_CASE("teleport landing grade names never claim safety", "[unit][teleport]") {
  // Design review ruling 4: ground-only determination must not be
  // presented as "Safe" anywhere.
  REQUIRE(std::string(to_string(LandingGrade::Unknown)) == "unknown");
  REQUIRE(std::string(to_string(LandingGrade::GroundOnly)) == "ground_only");
  REQUIRE(std::string(to_string(LandingGrade::PhysicsValidated)) ==
          "physics_validated");
  REQUIRE(std::string(to_string(LandingGrade::CallerAcceptedRisk)) ==
          "caller_accepted_risk");
  for (const LandingGrade grade :
       {LandingGrade::Unknown, LandingGrade::GroundOnly,
        LandingGrade::PhysicsValidated, LandingGrade::CallerAcceptedRisk}) {
    REQUIRE(std::string(to_string(grade)).find("safe") == std::string::npos);
  }
}

TEST_CASE("teleport velocity policies resolve explicitly", "[unit][teleport]") {
  const Vec3 current{3.0f, -1.0f, 2.0f};
  const Vec3 set_value{0.5f, 4.0f, -2.0f};

  const Vec3 preserved =
      resolve_velocity(VelocityPolicyKind::PreserveWorldVelocity, current, set_value);
  REQUIRE(preserved.x == 3.0f);
  REQUIRE(preserved.y == -1.0f);
  REQUIRE(preserved.z == 2.0f);

  const Vec3 cleared =
      resolve_velocity(VelocityPolicyKind::ClearVelocity, current, set_value);
  REQUIRE(cleared.x == 0.0f);
  REQUIRE(cleared.y == 0.0f);
  REQUIRE(cleared.z == 0.0f);

  const Vec3 set =
      resolve_velocity(VelocityPolicyKind::SetVelocity, current, set_value);
  REQUIRE(set.x == 0.5f);
  REQUIRE(set.y == 4.0f);
  REQUIRE(set.z == -2.0f);
}

TEST_CASE("teleport required chunks cover the destination footprint",
          "[unit][teleport]") {
  // Radius 0: destination chunk only.
  REQUIRE(required_chunks(WorldPosition{250.0, 0.0, 250.0}, 0.0) ==
          std::vector<ChunkCoord>{ChunkCoord{0, 0}});
  // Center of a chunk with a small footprint: still one chunk.
  REQUIRE(required_chunks(WorldPosition{250.0, 0.0, 250.0}, 100.0) ==
          std::vector<ChunkCoord>{ChunkCoord{0, 0}});
  // Near a corner with footprint crossing both borders: four chunks.
  const auto corner = required_chunks(WorldPosition{499.0, 0.0, 499.0}, 5.0);
  REQUIRE(corner.size() == 4);
  REQUIRE(corner == std::vector<ChunkCoord>{ChunkCoord{0, 0}, ChunkCoord{0, 1},
                                            ChunkCoord{1, 0}, ChunkCoord{1, 1}});
  // Near one border only: two chunks.
  REQUIRE(required_chunks(WorldPosition{499.0, 0.0, 250.0}, 5.0).size() == 2);
  // Negative coordinates use floor semantics (chunk -1 holds -1 m).
  REQUIRE(required_chunks(WorldPosition{-1.0, 0.0, -1.0}, 0.0) ==
          std::vector<ChunkCoord>{ChunkCoord{-1, -1}});
  // Large footprint: every returned chunk is truly within the
  // radius, and the home chunk is included exactly once.
  const WorldPosition dest{250.0, 0.0, 250.0};
  const auto wide = required_chunks(dest, 1200.0);
  REQUIRE(wide.size() > 9);
  std::size_t home_count = 0;
  for (const ChunkCoord coord : wide) {
    REQUIRE(chunk_rect_distance(coord, dest) <= 1200.0);
    if (coord == ChunkCoord{0, 0}) ++home_count;
  }
  REQUIRE(home_count == 1);
  // Invalid radii fall back to the destination chunk (validation
  // rejects such requests before this matters).
  REQUIRE(required_chunks(dest, -3.0).size() == 1);
  REQUIRE(required_chunks(dest, std::numeric_limits<double>::quiet_NaN()).size() == 1);
}
