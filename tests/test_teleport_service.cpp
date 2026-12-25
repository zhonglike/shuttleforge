// TeleportService runtime tests (WF-WORLD-001 Phase B): request
// lifecycle, protection centers, streaming wait, timeout, cancel,
// actor destruction, atomic commit, anchors, persistence, capacity
// admission. Maps to design tests T-01..T-14 plus the design
// review's cross-module additions (docs/reviews/
// WORLD_001_DESIGN_REVIEW.md section 5).

#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <filesystem>
#include <mutex>
#include <string>
#include <vector>

#ifdef _WIN32
#include <process.h>
#define getpid _getpid
#else
#include <unistd.h>
#endif

#include "catch_amalgamated.hpp"
#include <limits>

#include "weftforge/world/heightfield_landing.h"
#include "weftforge/world/teleport_service.h"
#include "weftforge/world/world_save.h"

using namespace wf::world;
using wf::JobSystem;
using wf::Quat;
using wf::Vec3;

namespace {

constexpr std::uint64_t kSourceCenterId = 1;
const WorldPosition kHome{250.0, 0.0, 250.0};

class FailCoordSource final : public IChunkContentSource {
 public:
  explicit FailCoordSource(ChunkCoord bad) : bad_(bad) {}
  wf::Result<ChunkContent> load(ChunkCoord coord) override {
    if (coord == bad_) {
      ++failures;
      return wf::make_error(wf::ErrorCode::Unavailable, "permanent chunk failure");
    }
    return inner_.load(coord);
  }
  std::atomic<int> failures{0};

 private:
  ChunkCoord bad_;
  ProceduralChunkSource inner_{11};
};

class FlakyCoordSource final : public IChunkContentSource {
 public:
  FlakyCoordSource(ChunkCoord coord, int failures_before_success)
      : coord_(coord), remaining_(failures_before_success) {}
  wf::Result<ChunkContent> load(ChunkCoord coord) override {
    if (coord == coord_ && remaining_ > 0) {
      --remaining_;
      return wf::make_error(wf::ErrorCode::Unavailable, "flaky chunk failure");
    }
    return inner_.load(coord);
  }

 private:
  ChunkCoord coord_;
  std::atomic<int> remaining_;
  ProceduralChunkSource inner_{11};
};

// Blocks loads of one chunk until released (deterministic waits).
class SlowCoordSource final : public IChunkContentSource {
 public:
  explicit SlowCoordSource(ChunkCoord slow) : slow_(slow) {}
  wf::Result<ChunkContent> load(ChunkCoord coord) override {
    if (coord == slow_) {
      entered_ = true;
      std::unique_lock<std::mutex> lock(mutex_);
      cv_.wait(lock, [this] { return released_; });
    }
    return inner_.load(coord);
  }
  bool entered() const { return entered_.load(); }
  void release() {
    {
      std::lock_guard<std::mutex> lock(mutex_);
      released_ = true;
    }
    cv_.notify_all();
  }

 private:
  ChunkCoord slow_;
  ProceduralChunkSource inner_{11};
  std::atomic<bool> entered_{false};
  std::mutex mutex_;
  std::condition_variable cv_;
  bool released_ = false;
};

struct RecordingAdapter final : ITeleportPhysicsAdapter {
  bool fail_prepare = false;
  bool destroy_actor_on_prepare = false;
  WorldInstance* instance = nullptr;
  Vec3 current_velocity{3.0f, -1.0f, 2.0f};
  int prepares = 0;
  int commits = 0;
  int aborts = 0;
  std::optional<Vec3> last_velocity;
  std::optional<Vec3> last_angular_velocity;
  Quat last_orientation{};
  WorldPosition last_landing{};

  wf::Result<std::unique_ptr<PreparedTeleport>> prepare(
      const TeleportRequest& request, const WorldPosition& landing) override {
    ++prepares;
    last_landing = landing;
    if (destroy_actor_on_prepare && instance != nullptr) {
      (void)instance->destroy_object(request.actor);
    }
    if (fail_prepare) {
      return wf::make_error(wf::ErrorCode::Unavailable, "adapter refuses");
    }
    auto prepared = std::make_unique<PreparedTeleport>();
    prepared->current_velocity = current_velocity;
    return wf::Result<std::unique_ptr<PreparedTeleport>>(std::move(prepared));
  }
  void commit(PreparedTeleport& /*prepared*/,
              const std::optional<Vec3>& applied_velocity,
              const std::optional<Vec3>& applied_angular_velocity,
              const Quat& orientation) override {
    ++commits;
    last_velocity = applied_velocity;
    last_angular_velocity = applied_angular_velocity;
    last_orientation = orientation;
  }
  void abort(PreparedTeleport& /*prepared*/) override { ++aborts; }
  bool applies_velocity() const override { return true; }
  bool applies_orientation() const override { return true; }
};

struct StubLandingProvider final : ILandingSafetyProvider {
  LandingGrade grade = LandingGrade::GroundOnly;
  bool adjust = false;
  WorldPosition adjusted_landing{};
  LandingAssessment assess(const TeleportRequest& /*request*/,
                           const WorldPosition& destination) override {
    LandingAssessment out;
    out.grade = grade;
    out.landing = adjust ? adjusted_landing : destination;
    out.adjusted = adjust;
    out.detail = "ground_only";
    return out;
  }
};

struct Fixture {
  JobSystem jobs{2};
  std::unique_ptr<IChunkContentSource> source;
  PartitionConfig partition_config;
  std::unique_ptr<WorldPartition> partition;
  std::unique_ptr<WorldInstance> instance;
  std::unique_ptr<TeleportService> service;
  WorldObjectId actor;
  double monotonic = 1000.0;

  explicit Fixture(std::unique_ptr<IChunkContentSource> src,
                   TeleportServiceConfig service_config = {},
                   PartitionConfig pcfg = {}) {
    source = std::move(src);
    partition_config = pcfg;
    if (partition_config.max_loaded_chunks == 256) {
      partition_config.max_loaded_chunks = 100000;
      partition_config.max_bytes = 1ull << 30;
    }
    jobs.start();
    partition = std::make_unique<WorldPartition>(jobs, *source, partition_config);
    instance = WorldInstance::create("teleport-test", 42);
    instance->time().set_max_simulation_steps(1000000);
    auto created = TeleportService::create(*instance, *partition, service_config);
    REQUIRE(created.ok());
    service = std::move(created.value());
    service->set_monotonic_clock([this] { return monotonic; });

    auto obj = instance->create_object(kHome);
    REQUIRE(obj.ok());
    actor = obj.value();

    LoadCenter home;
    home.id = kSourceCenterId;
    home.kind = LoadCenterKind::Player;
    home.position = kHome;
    home.radius_m = 600.0;
    home.priority = 50;
    partition->upsert_load_center(home);
    settle();
    REQUIRE(partition->state(chunk_of(kHome)) == ChunkState::Loaded);
    instance->clear_all_dirty();
  }

  // WORLD-B-A01: loop-iteration outcomes are accumulated and
  // asserted once after the loop. Asserting inside a loop whose
  // round count depends on asynchronous job completion made the
  // total assertion count run-dependent (456,709 vs 456,708)
  // without changing what was actually verified.
  bool all_waits_idle = true;

  // Host loop: partition update -> job completion -> service
  // update (the safe boundary), with simulation time advancing.
  void drive(int rounds = 1, double sim_dt = 0.1) {
    for (int i = 0; i < rounds; ++i) {
      partition->update();
      all_waits_idle = jobs.wait_idle(30.0) && all_waits_idle;
      partition->poll_completions();
      partition->update();
      instance->time().advance(sim_dt);
      service->update();
    }
  }

  void settle() {
    bool settled = false;
    for (int round = 0; round < 40; ++round) {
      partition->update();
      all_waits_idle = jobs.wait_idle(30.0) && all_waits_idle;
      partition->poll_completions();
      if (partition->stats().loading == 0) {
        settled = true;
        break;
      }
    }
    REQUIRE(all_waits_idle);
    REQUIRE(settled);
  }

  TeleportStatus drive_until_terminal(TeleportHandle handle, int max_rounds = 200,
                                      double sim_dt = 0.1) {
    bool polls_ok = true;
    for (int round = 0; round < max_rounds; ++round) {
      auto status = service->poll(handle);
      polls_ok = status.ok() && polls_ok;
      if (status.ok() && is_terminal(status.value().state)) {
        REQUIRE(polls_ok);
        REQUIRE(all_waits_idle);
        return status.value();
      }
      drive(1, sim_dt);
    }
    auto status = service->poll(handle);
    polls_ok = status.ok() && polls_ok;
    REQUIRE(polls_ok);
    REQUIRE(all_waits_idle);
    REQUIRE((status.ok() && is_terminal(status.value().state)));
    return status.value();
  }

  TeleportRequest make_request(WorldPosition destination) {
    TeleportRequest request;
    request.actor = actor;
    request.destination = destination;
    request.target_orientation = Quat::identity();
    request.velocity_policy = VelocityPolicyKind::ClearVelocity;
    request.timeout_seconds = 30.0;
    request.landing_policy = LandingPolicyKind::CallerAcceptsRisk;
    request.source = "test";
    return request;
  }

  WorldPosition actor_position() const {
    const WorldObject* obj = instance->find_object(actor);
    REQUIRE(obj != nullptr);
    return obj->position;
  }

  std::vector<TeleportEvent> events() { return service->drain_events(); }

  bool has_center(std::uint64_t id) const {
    for (const LoadCenter& center : partition->load_centers()) {
      if (center.id == id) return true;
    }
    return false;
  }
};

std::vector<TeleportEventKind> kinds_of(const std::vector<TeleportEvent>& events) {
  std::vector<TeleportEventKind> out;
  for (const TeleportEvent& e : events) out.push_back(e.kind);
  return out;
}

}  // namespace

TEST_CASE("teleport T-01 basic commit moves actor and emits ordered events",
          "[unit][teleport]") {
  Fixture fx(std::make_unique<ProceduralChunkSource>(11));
  const WorldPosition dest{750.0, 0.0, 250.0};  // neighbor chunk (1,0)
  auto handle = fx.service->request(fx.make_request(dest));
  REQUIRE(handle.ok());
  const TeleportStatus status = fx.drive_until_terminal(handle.value());
  REQUIRE(status.state == TeleportState::Completed);
  REQUIRE(fx.actor_position() == dest);
  REQUIRE(status.landing_grade == LandingGrade::CallerAcceptedRisk);
  REQUIRE(status.footprint_source == FootprintSource::PhaseBCDefault);
  REQUIRE(status.anchor.valid());  // no actor-owned center bound

  const auto events = fx.events();
  REQUIRE(kinds_of(events) ==
          std::vector<TeleportEventKind>{
              TeleportEventKind::Requested, TeleportEventKind::PreparingDestination,
              TeleportEventKind::DestinationReady, TeleportEventKind::Committed,
              TeleportEventKind::AnchorCreated, TeleportEventKind::Completed});
  std::uint64_t last_sequence = 0;
  for (const TeleportEvent& e : events) {
    REQUIRE(e.sequence > last_sequence);
    last_sequence = e.sequence;
  }
  // Index + dirty reflect the commit (T-09 atomicity surface).
  REQUIRE(fx.instance->query_chunk(ChunkCoord{0, 0}).empty());
  REQUIRE(fx.instance->query_chunk(ChunkCoord{1, 0}).size() == 1);
  REQUIRE(fx.instance->chunk_dirty(ChunkCoord{0, 0}));
  REQUIRE(fx.instance->chunk_dirty(ChunkCoord{1, 0}));
  // Anchor keeps the destination demanded.
  REQUIRE(fx.partition->chunk_demanded(ChunkCoord{1, 0}));
  REQUIRE(fx.service->stats().anchors_active == 1);
  REQUIRE(fx.service->stats().protection_centers_active == 0);
}

TEST_CASE("teleport RejectIfUnsafe without provider rejects Unknown grade",
          "[unit][teleport]") {
  Fixture fx(std::make_unique<ProceduralChunkSource>(11));
  TeleportRequest request = fx.make_request(WorldPosition{750.0, 0.0, 250.0});
  request.landing_policy = LandingPolicyKind::RejectIfUnsafe;
  auto handle = fx.service->request(request);
  REQUIRE(handle.ok());
  const TeleportStatus status = fx.drive_until_terminal(handle.value());
  REQUIRE(status.state == TeleportState::Failed);
  REQUIRE(status.reason == TeleportFailReason::LandingRejected);
  REQUIRE(status.landing_grade == LandingGrade::Unknown);
  REQUIRE(fx.actor_position() == kHome);
  REQUIRE_FALSE(fx.instance->chunk_dirty(ChunkCoord{1, 0}));
  REQUIRE(fx.service->stats().protection_centers_active == 0);
}

TEST_CASE("teleport T-02/T-08 streaming wait protects source and delays commit",
          "[unit][teleport]") {
  const ChunkCoord dest_chunk{4, 0};
  auto slow = std::make_unique<SlowCoordSource>(dest_chunk);
  SlowCoordSource* slow_ptr = slow.get();
  Fixture fx(std::move(slow));
  const WorldPosition dest{2250.0, 0.0, 250.0};
  auto handle = fx.service->request(fx.make_request(dest));
  REQUIRE(handle.ok());

  // Drive while the destination load is blocked. Bounded wait
  // for the load job to actually start (admission happens on the
  // partition update after the protection center appears).
  // WORLD-B-A01: accumulate per-round invariants, assert once.
  bool source_protected = true;
  bool polls_ok = true;
  bool stayed_non_terminal = true;
  // Time-bounded (not round-count): a loaded host may not start
  // the load worker within a fixed iteration budget.
  const auto entered_deadline =
      std::chrono::steady_clock::now() + std::chrono::seconds(30);
  while (!slow_ptr->entered() &&
         std::chrono::steady_clock::now() < entered_deadline) {
    fx.partition->update();
    fx.service->update();
    (void)fx.jobs.wait_idle(0.05);
    // Source protection invariance at every observable moment.
    source_protected =
        fx.partition->chunk_demanded(ChunkCoord{0, 0}) &&
        fx.partition->state(ChunkCoord{0, 0}) == ChunkState::Loaded &&
        fx.actor_position() == kHome && source_protected;
    auto status = fx.service->poll(handle.value());
    polls_ok = status.ok() && polls_ok;
    stayed_non_terminal =
        status.ok() && !is_terminal(status.value().state) && stayed_non_terminal;
  }
  REQUIRE(source_protected);
  REQUIRE(polls_ok);
  REQUIRE(stayed_non_terminal);
  REQUIRE(slow_ptr->entered());
  REQUIRE(fx.partition->chunk_demanded(dest_chunk));  // protection center demand

  slow_ptr->release();
  const TeleportStatus status = fx.drive_until_terminal(handle.value());
  REQUIRE(status.state == TeleportState::Completed);
  REQUIRE(fx.actor_position() == dest);
  const auto events = fx.events();
  bool saw_waiting = false;
  bool waiting_pending_positive = true;
  for (const TeleportEvent& e : events) {
    if (e.kind == TeleportEventKind::WaitingForStreaming) {
      saw_waiting = true;
      waiting_pending_positive =
          e.pending_chunks >= 1 && waiting_pending_positive;
    }
  }
  REQUIRE(saw_waiting);
  REQUIRE(waiting_pending_positive);
}

TEST_CASE("teleport T-03 destination load failure rolls back after retries",
          "[unit][teleport]") {
  const ChunkCoord dest_chunk{3, 0};
  Fixture fx(std::make_unique<FailCoordSource>(dest_chunk));
  auto handle = fx.service->request(fx.make_request(WorldPosition{1750.0, 0.0, 250.0}));
  REQUIRE(handle.ok());
  const TeleportStatus status = fx.drive_until_terminal(handle.value(), 400);
  REQUIRE(status.state == TeleportState::Failed);
  REQUIRE(status.reason == TeleportFailReason::DestinationLoadFailed);
  REQUIRE(fx.actor_position() == kHome);
  REQUIRE(fx.service->stats().destination_load_failures == 1);
  REQUIRE(fx.service->stats().protection_centers_active == 0);
  // Source center untouched by the failure.
  REQUIRE(fx.has_center(kSourceCenterId));
  REQUIRE(fx.partition->state(ChunkCoord{0, 0}) == ChunkState::Loaded);
  REQUIRE_FALSE(fx.instance->chunk_dirty(dest_chunk));
}

TEST_CASE("teleport destination retry succeeds after transient failures",
          "[unit][teleport]") {
  const ChunkCoord dest_chunk{3, 0};
  // Partition internal retries (3) plus one service retry round
  // must be enough: fail 4 times total.
  Fixture fx(std::make_unique<FlakyCoordSource>(dest_chunk, 4));
  auto handle = fx.service->request(fx.make_request(WorldPosition{1750.0, 0.0, 250.0}));
  REQUIRE(handle.ok());
  const TeleportStatus status = fx.drive_until_terminal(handle.value(), 400);
  REQUIRE(status.state == TeleportState::Completed);
  REQUIRE(fx.actor_position() == WorldPosition{1750.0, 0.0, 250.0});
}

TEST_CASE("teleport T-04 timeout fires on simulation clock only",
          "[unit][teleport]") {
  PartitionConfig pcfg;
  pcfg.max_loaded_chunks = 5;  // home center (600 m) already fills this
  pcfg.max_bytes = 1ull << 30;
  Fixture fx(std::make_unique<ProceduralChunkSource>(11), {}, pcfg);
  TeleportRequest request = fx.make_request(WorldPosition{5250.0, 0.0, 250.0});
  request.timeout_seconds = 1.0;
  auto handle = fx.service->request(request);
  REQUIRE(handle.ok());

  // Paused simulation: real frames pass, timeout must not advance.
  REQUIRE(fx.instance->time().set_paused(ClockDomain::Simulation, true).ok());
  fx.drive(10, 0.5);
  auto paused_status = fx.service->poll(handle.value());
  REQUIRE(paused_status.ok());
  REQUIRE_FALSE(is_terminal(paused_status.value().state));
  REQUIRE(paused_status.value().waited_sim_seconds < 0.01);
  REQUIRE(paused_status.value().waited_real_seconds >= 0.0);

  REQUIRE(fx.instance->time().set_paused(ClockDomain::Simulation, false).ok());
  const TeleportStatus status = fx.drive_until_terminal(handle.value(), 100, 0.5);
  REQUIRE(status.state == TeleportState::Failed);
  REQUIRE(status.reason == TeleportFailReason::Timeout);
  REQUIRE(fx.actor_position() == kHome);
  REQUIRE(fx.service->stats().timeouts == 1);
  REQUIRE(fx.service->stats().protection_centers_active == 0);
}

TEST_CASE("teleport T-05 cancel during wait frees slot and protection",
          "[unit][teleport]") {
  const ChunkCoord dest_chunk{4, 0};
  auto slow = std::make_unique<SlowCoordSource>(dest_chunk);
  SlowCoordSource* slow_ptr = slow.get();
  Fixture fx(std::move(slow));
  auto handle = fx.service->request(fx.make_request(WorldPosition{2250.0, 0.0, 250.0}));
  REQUIRE(handle.ok());
  fx.partition->update();
  fx.service->update();
  REQUIRE(fx.service->stats().protection_centers_active == 1);

  REQUIRE(fx.service->cancel(handle.value()).ok());
  REQUIRE(fx.service->stats().protection_centers_active == 0);
  REQUIRE(fx.actor_position() == kHome);
  auto status = fx.service->poll(handle.value());
  REQUIRE(status.ok());
  REQUIRE(status.value().state == TeleportState::Cancelled);

  // Slot freed synchronously: a new request is accepted at once.
  auto second = fx.service->request(fx.make_request(WorldPosition{750.0, 0.0, 250.0}));
  REQUIRE(second.ok());
  // Terminal cancel is a named rejection; unknown handle NotFound.
  const auto again = fx.service->cancel(handle.value());
  REQUIRE_FALSE(again.ok());
  REQUIRE(again.error().code == wf::ErrorCode::InvalidArgument);
  const auto unknown = fx.service->cancel(TeleportHandle{9999});
  REQUIRE_FALSE(unknown.ok());
  REQUIRE(unknown.error().code == wf::ErrorCode::NotFound);

  slow_ptr->release();
  const TeleportStatus done = fx.drive_until_terminal(second.value());
  REQUIRE(done.state == TeleportState::Completed);
  REQUIRE(fx.actor_position() == WorldPosition{750.0, 0.0, 250.0});
}

TEST_CASE("teleport cancel before first update wins over queued commit",
          "[unit][teleport]") {
  Fixture fx(std::make_unique<ProceduralChunkSource>(11));
  // Destination chunk already resident via the home center radius.
  auto handle = fx.service->request(fx.make_request(WorldPosition{750.0, 0.0, 250.0}));
  REQUIRE(handle.ok());
  REQUIRE(fx.service->cancel(handle.value()).ok());
  fx.drive(3);
  REQUIRE(fx.actor_position() == kHome);
  auto status = fx.service->poll(handle.value());
  REQUIRE(status.value().state == TeleportState::Cancelled);
}

TEST_CASE("teleport T-06 actor destruction terminates request safely",
          "[unit][teleport]") {
  SECTION("destroy without notify is caught at the next boundary") {
    const ChunkCoord dest_chunk{4, 0};
    auto slow = std::make_unique<SlowCoordSource>(dest_chunk);
    SlowCoordSource* slow_ptr = slow.get();
    Fixture fx(std::move(slow));
    auto handle = fx.service->request(fx.make_request(WorldPosition{2250.0, 0.0, 250.0}));
    REQUIRE(handle.ok());
    fx.partition->update();
    fx.service->update();
    REQUIRE(fx.instance->destroy_object(fx.actor).ok());
    fx.service->update();
    auto status = fx.service->poll(handle.value());
    REQUIRE(status.ok());
    REQUIRE(status.value().state == TeleportState::Cancelled);
    REQUIRE(status.value().reason == TeleportFailReason::ActorDestroyed);
    REQUIRE(fx.service->stats().protection_centers_active == 0);
    slow_ptr->release();
    fx.drive(3);
    REQUIRE(fx.instance->object_count() == 0);
  }
  SECTION("notify fast path cancels immediately") {
    Fixture fx(std::make_unique<ProceduralChunkSource>(11));
    auto handle = fx.service->request(fx.make_request(WorldPosition{2250.0, 0.0, 250.0}));
    REQUIRE(handle.ok());
    fx.service->notify_actor_destroyed(fx.actor);
    auto status = fx.service->poll(handle.value());
    REQUIRE(status.value().state == TeleportState::Cancelled);
    REQUIRE(status.value().reason == TeleportFailReason::ActorDestroyed);
    REQUIRE(fx.service->stats().active_requests == 0);
  }
}

TEST_CASE("teleport T-07 same-actor concurrency rejected, multi-actor order stable",
          "[unit][teleport]") {
  Fixture fx(std::make_unique<ProceduralChunkSource>(11));
  auto first = fx.service->request(fx.make_request(WorldPosition{750.0, 0.0, 250.0}));
  REQUIRE(first.ok());
  const auto second = fx.service->request(fx.make_request(WorldPosition{1250.0, 0.0, 250.0}));
  REQUIRE_FALSE(second.ok());
  REQUIRE(second.error().code == wf::ErrorCode::AlreadyExists);
  REQUIRE(second.error().message.find(std::to_string(first.value().id)) !=
          std::string::npos);
  // The original request is unmodified and completes to its target.
  const TeleportStatus status = fx.drive_until_terminal(first.value());
  REQUIRE(status.state == TeleportState::Completed);
  REQUIRE(fx.actor_position() == WorldPosition{750.0, 0.0, 250.0});
  fx.events();

  // Two actors, same boundary: commits follow handle order.
  auto other = fx.instance->create_object(WorldPosition{250.0, 0.0, 750.0});
  REQUIRE(other.ok());
  TeleportRequest ra = fx.make_request(WorldPosition{1250.0, 0.0, 250.0});
  TeleportRequest rb = fx.make_request(WorldPosition{1250.0, 0.0, 750.0});
  rb.actor = other.value();
  auto ha = fx.service->request(ra);
  auto hb = fx.service->request(rb);
  REQUIRE(ha.ok());
  REQUIRE(hb.ok());
  REQUIRE(ha.value().id < hb.value().id);
  REQUIRE(fx.drive_until_terminal(ha.value()).state == TeleportState::Completed);
  REQUIRE(fx.drive_until_terminal(hb.value()).state == TeleportState::Completed);
  std::vector<std::uint64_t> commit_order;
  for (const TeleportEvent& e : fx.events()) {
    if (e.kind == TeleportEventKind::Committed) commit_order.push_back(e.handle.id);
  }
  REQUIRE(commit_order == std::vector<std::uint64_t>{ha.value().id, hb.value().id});
}

TEST_CASE("teleport T-10/T-11 velocity and orientation transport independently",
          "[unit][teleport]") {
  Fixture fx(std::make_unique<ProceduralChunkSource>(11));
  RecordingAdapter adapter;
  fx.service->set_physics_adapter(&adapter);
  const Quat yaw = Quat::from_axis_angle(Vec3{0.0f, 1.0f, 0.0f}, 1.2f);

  SECTION("preserve uses adapter-known current velocity") {
    TeleportRequest request = fx.make_request(WorldPosition{750.0, 0.0, 250.0});
    request.velocity_policy = VelocityPolicyKind::PreserveWorldVelocity;
    request.target_orientation = yaw;
    auto handle = fx.service->request(request);
    REQUIRE(handle.ok());
    const TeleportStatus status = fx.drive_until_terminal(handle.value());
    REQUIRE(status.state == TeleportState::Completed);
    REQUIRE(status.velocity_applied);
    REQUIRE(status.applied_velocity.has_value());
    REQUIRE(status.applied_velocity->x == 3.0f);
    REQUIRE(status.applied_velocity->y == -1.0f);
    REQUIRE(status.orientation_applied);
    REQUIRE(status.applied_orientation.x == yaw.x);
    REQUIRE(status.applied_orientation.w == yaw.w);
    REQUIRE(adapter.commits == 1);
  }
  SECTION("clear zeroes velocity but keeps target orientation") {
    TeleportRequest request = fx.make_request(WorldPosition{750.0, 0.0, 250.0});
    request.velocity_policy = VelocityPolicyKind::ClearVelocity;
    request.target_orientation = yaw;
    auto handle = fx.service->request(request);
    REQUIRE(handle.ok());
    const TeleportStatus status = fx.drive_until_terminal(handle.value());
    REQUIRE(status.applied_velocity.has_value());
    REQUIRE(status.applied_velocity->x == 0.0f);
    REQUIRE(status.applied_orientation.w == yaw.w);
  }
  SECTION("set applies the explicit velocity") {
    TeleportRequest request = fx.make_request(WorldPosition{750.0, 0.0, 250.0});
    request.velocity_policy = VelocityPolicyKind::SetVelocity;
    request.set_velocity = Vec3{0.5f, 4.0f, -2.0f};
    auto handle = fx.service->request(request);
    REQUIRE(handle.ok());
    const TeleportStatus status = fx.drive_until_terminal(handle.value());
    REQUIRE(status.applied_velocity->y == 4.0f);
    REQUIRE(adapter.last_velocity->z == -2.0f);
  }
}

TEST_CASE("teleport NullAdapter records transport without claiming application",
          "[unit][teleport]") {
  Fixture fx(std::make_unique<ProceduralChunkSource>(11));
  TeleportRequest request = fx.make_request(WorldPosition{750.0, 0.0, 250.0});
  request.velocity_policy = VelocityPolicyKind::PreserveWorldVelocity;
  auto handle = fx.service->request(request);
  REQUIRE(handle.ok());
  const TeleportStatus status = fx.drive_until_terminal(handle.value());
  REQUIRE(status.state == TeleportState::Completed);
  REQUIRE_FALSE(status.velocity_applied);
  REQUIRE_FALSE(status.orientation_applied);
  // Preserve with unknown current velocity stays unresolved.
  REQUIRE_FALSE(status.applied_velocity.has_value());
}

TEST_CASE("teleport prepare failure has zero world side effects",
          "[unit][teleport]") {
  Fixture fx(std::make_unique<ProceduralChunkSource>(11));
  RecordingAdapter adapter;
  adapter.fail_prepare = true;
  fx.service->set_physics_adapter(&adapter);
  const std::size_t centers_before = fx.partition->load_centers().size();
  auto handle = fx.service->request(fx.make_request(WorldPosition{750.0, 0.0, 250.0}));
  REQUIRE(handle.ok());
  const TeleportStatus status = fx.drive_until_terminal(handle.value());
  REQUIRE(status.state == TeleportState::Failed);
  REQUIRE(status.reason == TeleportFailReason::AdapterRejected);
  REQUIRE(fx.actor_position() == kHome);
  REQUIRE_FALSE(fx.instance->chunk_dirty(ChunkCoord{0, 0}));
  REQUIRE_FALSE(fx.instance->chunk_dirty(ChunkCoord{1, 0}));
  REQUIRE(fx.partition->load_centers().size() == centers_before);
  REQUIRE(adapter.commits == 0);
  REQUIRE(fx.service->stats().protection_centers_active == 0);
}

TEST_CASE("teleport commit contract violation is a named consistency error",
          "[unit][teleport]") {
  Fixture fx(std::make_unique<ProceduralChunkSource>(11));
  RecordingAdapter adapter;
  adapter.instance = fx.instance.get();
  adapter.destroy_actor_on_prepare = true;  // hostile adapter
  fx.service->set_physics_adapter(&adapter);
  auto handle = fx.service->request(fx.make_request(WorldPosition{750.0, 0.0, 250.0}));
  REQUIRE(handle.ok());
  const TeleportStatus status = fx.drive_until_terminal(handle.value());
  REQUIRE(status.state == TeleportState::Failed);
  REQUIRE(status.reason == TeleportFailReason::CommitConsistencyError);
  REQUIRE(fx.service->stats().consistency_errors == 1);
  REQUIRE(adapter.commits == 0);
  REQUIRE(adapter.aborts == 1);
  REQUIRE(fx.service->stats().protection_centers_active == 0);
  REQUIRE(fx.service->stats().anchors_active == 0);
}

TEST_CASE("teleport landing provider grades drive RejectIfUnsafe and adjustment",
          "[unit][teleport]") {
  Fixture fx(std::make_unique<ProceduralChunkSource>(11));
  StubLandingProvider provider;
  fx.service->set_landing_provider(&provider);

  SECTION("GroundOnly rejects under RejectIfUnsafe without the explicit "
          "ground-only limitation") {
    TeleportRequest request = fx.make_request(WorldPosition{750.0, 0.0, 250.0});
    request.landing_policy = LandingPolicyKind::RejectIfUnsafe;
    auto handle = fx.service->request(request);
    REQUIRE(handle.ok());
    const TeleportStatus status = fx.drive_until_terminal(handle.value());
    REQUIRE(status.state == TeleportState::Failed);
    REQUIRE(status.reason == TeleportFailReason::LandingRejected);
    REQUIRE(status.landing_grade == LandingGrade::GroundOnly);
    REQUIRE(fx.actor_position() == kHome);
  }
  SECTION("GroundOnly commits under RejectIfUnsafe only with the explicit "
          "ground-only limitation, never called safe") {
    TeleportRequest request = fx.make_request(WorldPosition{750.0, 0.0, 250.0});
    request.landing_policy = LandingPolicyKind::RejectIfUnsafe;
    request.ground_only_satisfies_reject_if_unsafe = true;
    auto handle = fx.service->request(request);
    REQUIRE(handle.ok());
    const TeleportStatus status = fx.drive_until_terminal(handle.value());
    REQUIRE(status.state == TeleportState::Completed);
    REQUIRE(status.landing_grade == LandingGrade::GroundOnly);
    for (const TeleportEvent& e : fx.events()) {
      if (e.kind == TeleportEventKind::Committed) {
        REQUIRE(e.landing_grade == LandingGrade::GroundOnly);
        REQUIRE(e.detail.find("safe") == std::string::npos);
        REQUIRE(e.detail.find("physics_validated") == std::string::npos);
      }
    }
  }
  SECTION("FindSafeLanding adjusts and reports the actual landing") {
    provider.adjust = true;
    provider.adjusted_landing = WorldPosition{760.0, 1.5, 260.0};
    TeleportRequest request = fx.make_request(WorldPosition{750.0, 0.0, 250.0});
    request.landing_policy = LandingPolicyKind::FindSafeLanding;
    auto handle = fx.service->request(request);
    REQUIRE(handle.ok());
    const TeleportStatus status = fx.drive_until_terminal(handle.value());
    REQUIRE(status.state == TeleportState::Completed);
    REQUIRE(fx.actor_position() == WorldPosition{760.0, 1.5, 260.0});
    bool saw_adjusted = false;
    for (const TeleportEvent& e : fx.events()) {
      if (e.kind == TeleportEventKind::LandingAdjusted) {
        saw_adjusted = true;
        REQUIRE(e.to == WorldPosition{760.0, 1.5, 260.0});
      }
    }
    REQUIRE(saw_adjusted);
  }
  SECTION("FindSafeLanding without a provider fails honestly") {
    fx.service->set_landing_provider(nullptr);
    TeleportRequest request = fx.make_request(WorldPosition{750.0, 0.0, 250.0});
    request.landing_policy = LandingPolicyKind::FindSafeLanding;
    auto handle = fx.service->request(request);
    REQUIRE(handle.ok());
    const TeleportStatus status = fx.drive_until_terminal(handle.value());
    REQUIRE(status.state == TeleportState::Failed);
    REQUIRE(status.reason == TeleportFailReason::LandingRejected);
  }
}

TEST_CASE("teleport actor-owned center migrates at commit, anchor otherwise",
          "[unit][teleport]") {
  Fixture fx(std::make_unique<ProceduralChunkSource>(11));
  REQUIRE(fx.service->bind_actor_center(fx.actor, kSourceCenterId).ok());
  auto handle = fx.service->request(fx.make_request(WorldPosition{2250.0, 0.0, 250.0}));
  REQUIRE(handle.ok());
  // During the wait the actor center must not move (no early
  // migration, hard failure 4).
  fx.partition->update();
  fx.service->update();
  for (const LoadCenter& center : fx.partition->load_centers()) {
    if (center.id == kSourceCenterId) REQUIRE(center.position == kHome);
  }
  const TeleportStatus status = fx.drive_until_terminal(handle.value());
  REQUIRE(status.state == TeleportState::Completed);
  REQUIRE_FALSE(status.anchor.valid());  // radius 600 covers footprint 0
  bool migrated = false;
  for (const LoadCenter& center : fx.partition->load_centers()) {
    if (center.id == kSourceCenterId) {
      migrated = center.position == WorldPosition{2250.0, 0.0, 250.0};
    }
  }
  REQUIRE(migrated);
  REQUIRE(fx.service->stats().protection_centers_active == 0);
  REQUIRE(fx.service->stats().anchors_active == 0);
}

TEST_CASE("teleport anchor lifecycle: release idempotent, TTL holder-checked",
          "[unit][teleport]") {
  TeleportServiceConfig config;
  config.anchor_ttl_seconds = 10.0;
  Fixture fx(std::make_unique<ProceduralChunkSource>(11), config);
  auto handle = fx.service->request(fx.make_request(WorldPosition{2250.0, 0.0, 250.0}));
  REQUIRE(handle.ok());
  const TeleportStatus status = fx.drive_until_terminal(handle.value());
  REQUIRE(status.state == TeleportState::Completed);
  const TeleportAnchorHandle anchor = status.anchor;
  REQUIRE(anchor.valid());
  REQUIRE(fx.partition->chunk_demanded(ChunkCoord{4, 0}));

  // TTL expires while the actor still relies on the anchor:
  // deferred with an observable event, protection kept.
  fx.monotonic += 11.0;
  fx.service->update();
  REQUIRE(fx.service->stats().anchors_active == 1);
  bool deferred = false;
  for (const TeleportEvent& e : fx.events()) {
    if (e.kind == TeleportEventKind::AnchorTtlDeferred) deferred = true;
  }
  REQUIRE(deferred);
  REQUIRE(fx.partition->chunk_demanded(ChunkCoord{4, 0}));
  // TTL observability: deferral count/reason/dependency recorded.
  REQUIRE(fx.service->stats().anchor_ttl_deferrals == 1);
  const auto anchor_infos = fx.service->anchors();
  REQUIRE(anchor_infos.size() == 1);
  REQUIRE(anchor_infos[0].ttl_deferrals == 1);
  REQUIRE(anchor_infos[0].dependency_state == "relying");
  REQUIRE_FALSE(anchor_infos[0].last_ttl_deferral_reason.empty());

  // Actor walks away (gameplay movement): next expiry releases.
  REQUIRE(fx.instance->set_position(fx.actor, kHome).ok());
  fx.monotonic += 11.0;
  fx.service->update();
  REQUIRE(fx.service->stats().anchors_active == 0);
  REQUIRE(fx.service->stats().anchor_ttl_releases == 1);
  REQUIRE(fx.service->anchors()[0].dependency_state == "actor_moved_away");

  // Idempotent release + unknown handle rejection.
  REQUIRE(fx.service->release_anchor(anchor).ok());
  REQUIRE(fx.service->release_anchor(anchor).ok());
  const auto unknown = fx.service->release_anchor(TeleportAnchorHandle{4242});
  REQUIRE_FALSE(unknown.ok());
  REQUIRE(unknown.error().code == wf::ErrorCode::NotFound);
}

TEST_CASE("teleport anchor released when actor destroyed or own center covers",
          "[unit][teleport]") {
  Fixture fx(std::make_unique<ProceduralChunkSource>(11));
  auto handle = fx.service->request(fx.make_request(WorldPosition{2250.0, 0.0, 250.0}));
  REQUIRE(handle.ok());
  const TeleportStatus status = fx.drive_until_terminal(handle.value());
  REQUIRE(status.anchor.valid());
  fx.service->notify_actor_destroyed(fx.actor);
  REQUIRE(fx.service->stats().anchors_active == 0);
  bool released = false;
  for (const TeleportEvent& e : fx.events()) {
    if (e.kind == TeleportEventKind::AnchorReleased) released = true;
  }
  REQUIRE(released);
}

TEST_CASE("teleport protection capacity caps reject observably",
          "[unit][teleport]") {
  TeleportServiceConfig config;
  config.max_protection_centers_global = 2;
  config.max_protection_centers_per_instance = 2;
  const ChunkCoord slow_chunk{4, 0};
  auto slow = std::make_unique<SlowCoordSource>(slow_chunk);
  SlowCoordSource* slow_ptr = slow.get();
  Fixture fx(std::move(slow), config);

  auto h1 = fx.service->request(fx.make_request(WorldPosition{2250.0, 0.0, 250.0}));
  REQUIRE(h1.ok());
  auto other = fx.instance->create_object(WorldPosition{250.0, 0.0, 750.0});
  REQUIRE(other.ok());
  TeleportRequest r2 = fx.make_request(WorldPosition{2250.0, 0.0, 750.0});
  r2.actor = other.value();
  auto h2 = fx.service->request(r2);
  REQUIRE(h2.ok());
  fx.partition->update();
  fx.service->update();
  REQUIRE(fx.service->stats().protection_centers_active == 2);

  auto third = fx.instance->create_object(WorldPosition{750.0, 0.0, 750.0});
  REQUIRE(third.ok());
  TeleportRequest r3 = fx.make_request(WorldPosition{2250.0, 0.0, 1250.0});
  r3.actor = third.value();
  auto h3 = fx.service->request(r3);
  REQUIRE(h3.ok());
  fx.service->update();
  const TeleportStatus s3 = fx.service->poll(h3.value()).value();
  REQUIRE(s3.state == TeleportState::Failed);
  REQUIRE(s3.reason == TeleportFailReason::ProtectionCapacityExceeded);
  REQUIRE(fx.service->stats().protection_rejections == 1);
  // Existing source demand untouched by the rejection.
  REQUIRE(fx.partition->chunk_demanded(ChunkCoord{0, 0}));
  REQUIRE(fx.partition->state(ChunkCoord{0, 0}) == ChunkState::Loaded);
  slow_ptr->release();
}

TEST_CASE("teleport T-14 long distance, negative coords, four-chunk footprint",
          "[unit][teleport]") {
  Fixture fx(std::make_unique<ProceduralChunkSource>(11));
  TeleportRequest request = fx.make_request(WorldPosition{-1.0, 0.0, -1.0});
  request.footprint.radius_m = 5.0;  // crosses both borders at (-1,-1)
  auto handle = fx.service->request(request);
  REQUIRE(handle.ok());
  const TeleportStatus status = fx.drive_until_terminal(handle.value());
  REQUIRE(status.state == TeleportState::Completed);
  REQUIRE(status.footprint_source == FootprintSource::Explicit);
  REQUIRE(status.footprint_radius_m == 5.0);
  REQUIRE(fx.actor_position() == WorldPosition{-1.0, 0.0, -1.0});
  for (const ChunkCoord coord :
       {ChunkCoord{-1, -1}, ChunkCoord{-1, 0}, ChunkCoord{0, -1}, ChunkCoord{0, 0}}) {
    REQUIRE(fx.partition->state(coord) == ChunkState::Loaded);
  }
  // Long-distance jump across many chunks.
  auto far = fx.service->request(fx.make_request(WorldPosition{20250.0, 0.0, -10250.0}));
  REQUIRE(far.ok());
  REQUIRE(fx.drive_until_terminal(far.value()).state == TeleportState::Completed);
  REQUIRE(fx.actor_position() == WorldPosition{20250.0, 0.0, -10250.0});
  REQUIRE(fx.instance->object_count() == 1);
}

TEST_CASE("teleport T-13 save consistency before and after commit",
          "[unit][teleport]") {
  const ChunkCoord dest_chunk{4, 0};
  auto slow = std::make_unique<SlowCoordSource>(dest_chunk);
  SlowCoordSource* slow_ptr = slow.get();
  Fixture fx(std::move(slow));
  const std::filesystem::path dir =
      std::filesystem::temp_directory_path() /
      ("wf_teleport_save_test_" +
       std::to_string(static_cast<long long>(::getpid())));
  std::error_code ec;
  std::filesystem::remove_all(dir, ec);

  auto handle = fx.service->request(fx.make_request(WorldPosition{2250.0, 0.0, 250.0}));
  REQUIRE(handle.ok());
  fx.partition->update();
  fx.service->update();
  REQUIRE(fx.actor_position() == kHome);

  // Save during the wait: the actor persists at the source.
  auto saved = save_world(*fx.instance, dir.string());
  REQUIRE(saved.ok());
  auto loaded = load_world(dir.string());
  REQUIRE(loaded.ok());
  REQUIRE(loaded.value()->object_count() == 1);
  REQUIRE(loaded.value()->all_objects().front()->position == kHome);

  slow_ptr->release();
  REQUIRE(fx.drive_until_terminal(handle.value()).state == TeleportState::Completed);
  saved = save_world(*fx.instance, dir.string());
  REQUIRE(saved.ok());
  loaded = load_world(dir.string());
  REQUIRE(loaded.ok());
  REQUIRE(loaded.value()->object_count() == 1);
  REQUIRE(loaded.value()->all_objects().front()->position ==
          WorldPosition{2250.0, 0.0, 250.0});
  REQUIRE(loaded.value()->query_chunk(dest_chunk).size() == 1);
  REQUIRE(loaded.value()->query_chunk(ChunkCoord{0, 0}).empty());
  std::filesystem::remove_all(dir, ec);
}

namespace {

// Controlled height-grid source for Phase C provider tests.
class HeightGridSource final : public IChunkContentSource {
 public:
  enum class Mode { Flat, SlopePlane, Cliff, BadSize, NonFinite };
  explicit HeightGridSource(Mode mode) : mode_(mode) {}
  wf::Result<ChunkContent> load(ChunkCoord coord) override {
    ChunkContent content;
    content.coord = coord;
    if (mode_ == Mode::BadSize) {
      content.height_grid.assign(10, 1.0f);
      return content;
    }
    content.height_grid.reserve(kHeightGridSize * kHeightGridSize);
    for (int gz = 0; gz < kHeightGridSize; ++gz) {
      for (int gx = 0; gx < kHeightGridSize; ++gx) {
        float h = 12.0f;
        if (mode_ == Mode::SlopePlane) h = static_cast<float>(gx * 10);
        if (mode_ == Mode::Cliff) h = gx < 8 ? 0.0f : 100.0f;
        content.height_grid.push_back(h);
      }
    }
    if (mode_ == Mode::NonFinite) {
      content.height_grid[40] = std::numeric_limits<float>::quiet_NaN();
    }
    return content;
  }

 private:
  Mode mode_;
};

}  // namespace

TEST_CASE("heightfield provider: bilinear height, named data failures",
          "[unit][teleport]") {
  SECTION("flat and slope-plane heights interpolate exactly") {
    Fixture flat(std::make_unique<HeightGridSource>(HeightGridSource::Mode::Flat));
    HeightfieldLandingProvider provider(*flat.partition);
    const auto h = provider.ground_height(WorldPosition{250.0, 0.0, 250.0});
    REQUIRE(h.ok());
    REQUIRE(h.value() == Catch::Approx(12.0));

    Fixture slope(
        std::make_unique<HeightGridSource>(HeightGridSource::Mode::SlopePlane));
    HeightfieldLandingProvider slope_provider(*slope.partition);
    const auto at_grid = slope_provider.ground_height(WorldPosition{31.25, 0.0, 250.0});
    REQUIRE(at_grid.ok());
    REQUIRE(at_grid.value() == Catch::Approx(10.0));
    const auto mid = slope_provider.ground_height(WorldPosition{46.875, 0.0, 250.0});
    REQUIRE(mid.ok());
    REQUIRE(mid.value() == Catch::Approx(15.0));
    const GroundSupportResult support =
        slope_provider.assess_ground(WorldPosition{46.875, 0.0, 250.0}, 0.0);
    REQUIRE(support.supported);
    REQUIRE(support.slope == Catch::Approx(0.32).margin(1e-9));
  }
  SECTION("unloaded chunk is Unavailable, never a guessed height") {
    Fixture fx(std::make_unique<HeightGridSource>(HeightGridSource::Mode::Flat));
    HeightfieldLandingProvider provider(*fx.partition);
    const auto h = provider.ground_height(WorldPosition{5250.0, 0.0, 250.0});
    REQUIRE_FALSE(h.ok());
    REQUIRE(h.error().code == wf::ErrorCode::Unavailable);
    REQUIRE(h.error().message.rfind("ground_data_unavailable:", 0) == 0);
  }
  SECTION("malformed grids are ParseError") {
    Fixture bad(std::make_unique<HeightGridSource>(HeightGridSource::Mode::BadSize));
    HeightfieldLandingProvider bad_provider(*bad.partition);
    const auto h1 = bad_provider.ground_height(WorldPosition{250.0, 0.0, 250.0});
    REQUIRE_FALSE(h1.ok());
    REQUIRE(h1.error().code == wf::ErrorCode::ParseError);

    Fixture nan(std::make_unique<HeightGridSource>(HeightGridSource::Mode::NonFinite));
    HeightfieldLandingProvider nan_provider(*nan.partition);
    const auto h2 = nan_provider.ground_height(WorldPosition{250.0, 0.0, 250.0});
    REQUIRE_FALSE(h2.ok());
    REQUIRE(h2.error().code == wf::ErrorCode::ParseError);
    REQUIRE(h2.error().message.find("non-finite") != std::string::npos);
  }
  SECTION("cliff face rejects support; plateau supports") {
    Fixture fx(std::make_unique<HeightGridSource>(HeightGridSource::Mode::Cliff));
    HeightfieldLandingProvider provider(*fx.partition);
    const GroundSupportResult face =
        provider.assess_ground(WorldPosition{240.0, 0.0, 250.0}, 0.0);
    REQUIRE_FALSE(face.supported);
    REQUIRE(face.detail.rfind("ground_support_rejected:", 0) == 0);
    const GroundSupportResult plateau =
        provider.assess_ground(WorldPosition{400.0, 0.0, 250.0}, 0.0);
    REQUIRE(plateau.supported);
    REQUIRE(plateau.ground_height_m == Catch::Approx(100.0));
  }
  SECTION("footprint sample into an unloaded chunk rejects support") {
    Fixture fx(std::make_unique<HeightGridSource>(HeightGridSource::Mode::Flat));
    HeightfieldLandingProvider provider(*fx.partition);
    // Chunk (1,0) is resident (home center radius 600); the
    // footprint ring crosses into unloaded chunk (2,0).
    const GroundSupportResult edge =
        provider.assess_ground(WorldPosition{999.0, 0.0, 250.0}, 5.0);
    REQUIRE_FALSE(edge.supported);
    REQUIRE(edge.detail.find("footprint sample unavailable") != std::string::npos);
  }
}

TEST_CASE("heightfield provider drives the GroundOnly policy table",
          "[unit][teleport]") {
  SECTION("RejectIfUnsafe: GroundOnly needs the explicit limitation") {
    Fixture fx(std::make_unique<HeightGridSource>(HeightGridSource::Mode::Flat));
    HeightfieldLandingProvider provider(*fx.partition);
    fx.service->set_landing_provider(&provider);

    TeleportRequest strict = fx.make_request(WorldPosition{750.0, 0.0, 250.0});
    strict.landing_policy = LandingPolicyKind::RejectIfUnsafe;
    auto h1 = fx.service->request(strict);
    REQUIRE(h1.ok());
    const TeleportStatus s1 = fx.drive_until_terminal(h1.value());
    REQUIRE(s1.state == TeleportState::Failed);
    REQUIRE(s1.reason == TeleportFailReason::LandingRejected);
    REQUIRE(s1.landing_grade == LandingGrade::GroundOnly);
    REQUIRE(fx.actor_position() == kHome);

    TeleportRequest limited = fx.make_request(WorldPosition{750.0, 0.0, 250.0});
    limited.landing_policy = LandingPolicyKind::RejectIfUnsafe;
    limited.ground_only_satisfies_reject_if_unsafe = true;
    auto h2 = fx.service->request(limited);
    REQUIRE(h2.ok());
    const TeleportStatus s2 = fx.drive_until_terminal(h2.value());
    REQUIRE(s2.state == TeleportState::Completed);
    REQUIRE(s2.landing_grade == LandingGrade::GroundOnly);
    REQUIRE(fx.actor_position() == WorldPosition{750.0, 12.0, 250.0});
    for (const TeleportEvent& e : fx.events()) {
      if (e.kind == TeleportEventKind::Committed) {
        REQUIRE(e.detail.rfind("ground_only:", 0) == 0);
        REQUIRE(e.detail.find("safe") == std::string::npos);
        REQUIRE(e.detail.find("physics_validated") == std::string::npos);
      }
    }
  }
  SECTION("RejectIfUnsafe at a cliff face rejects even with the limitation") {
    Fixture fx(std::make_unique<HeightGridSource>(HeightGridSource::Mode::Cliff));
    HeightfieldLandingProvider provider(*fx.partition);
    fx.service->set_landing_provider(&provider);
    TeleportRequest request = fx.make_request(WorldPosition{240.0, 0.0, 250.0});
    request.landing_policy = LandingPolicyKind::RejectIfUnsafe;
    request.ground_only_satisfies_reject_if_unsafe = true;
    auto handle = fx.service->request(request);
    REQUIRE(handle.ok());
    const TeleportStatus status = fx.drive_until_terminal(handle.value());
    REQUIRE(status.state == TeleportState::Failed);
    REQUIRE(status.reason == TeleportFailReason::LandingRejected);
    REQUIRE(status.landing_grade == LandingGrade::Unknown);
    REQUIRE(fx.actor_position() == kHome);
  }
  SECTION("FindSafeLanding searches deterministically to supported ground") {
    WorldPosition first_landing;
    for (int run = 0; run < 2; ++run) {
      Fixture fx(std::make_unique<HeightGridSource>(HeightGridSource::Mode::Cliff));
      HeightfieldLandingProvider provider(*fx.partition);
      fx.service->set_landing_provider(&provider);
      TeleportRequest request = fx.make_request(WorldPosition{240.0, 0.0, 250.0});
      request.landing_policy = LandingPolicyKind::FindSafeLanding;
      request.landing_search_radius_m = 40.0;
      auto handle = fx.service->request(request);
      REQUIRE(handle.ok());
      const TeleportStatus status = fx.drive_until_terminal(handle.value());
      REQUIRE(status.state == TeleportState::Completed);
      REQUIRE(status.landing_grade == LandingGrade::GroundOnly);
      REQUIRE(status.landing.x != 240.0);
      REQUIRE((status.landing.y == 0.0 || status.landing.y == 100.0));
      bool saw_adjusted = false;
      for (const TeleportEvent& e : fx.events()) {
        if (e.kind == TeleportEventKind::LandingAdjusted) {
          saw_adjusted = true;
          REQUIRE(e.landing_grade == LandingGrade::GroundOnly);
          REQUIRE(e.detail.find("safe") == std::string::npos);
        }
      }
      REQUIRE(saw_adjusted);
      if (run == 0) {
        first_landing = status.landing;
      } else {
        REQUIRE(status.landing == first_landing);  // deterministic search
      }
    }
  }
  SECTION("FindSafeLanding exhausts honestly inside the cliff face") {
    Fixture fx(std::make_unique<HeightGridSource>(HeightGridSource::Mode::Cliff));
    HeightfieldLandingProvider provider(*fx.partition);
    fx.service->set_landing_provider(&provider);
    TeleportRequest request = fx.make_request(WorldPosition{240.0, 0.0, 250.0});
    request.landing_policy = LandingPolicyKind::FindSafeLanding;
    request.landing_search_radius_m = 2.0;
    auto handle = fx.service->request(request);
    REQUIRE(handle.ok());
    const TeleportStatus status = fx.drive_until_terminal(handle.value());
    REQUIRE(status.state == TeleportState::Failed);
    REQUIRE(status.reason == TeleportFailReason::LandingRejected);
    REQUIRE(status.detail.find("ground_search_exhausted:") != std::string::npos);
    REQUIRE(fx.actor_position() == kHome);
  }
  SECTION("CallerAcceptsRisk records risk and does not claim ground support") {
    Fixture fx(std::make_unique<HeightGridSource>(HeightGridSource::Mode::Cliff));
    HeightfieldLandingProvider provider(*fx.partition);
    fx.service->set_landing_provider(&provider);
    TeleportRequest request = fx.make_request(WorldPosition{240.0, 3.0, 250.0});
    request.landing_policy = LandingPolicyKind::CallerAcceptsRisk;
    auto handle = fx.service->request(request);
    REQUIRE(handle.ok());
    const TeleportStatus status = fx.drive_until_terminal(handle.value());
    REQUIRE(status.state == TeleportState::Completed);
    REQUIRE(status.landing_grade == LandingGrade::CallerAcceptedRisk);
    REQUIRE(fx.actor_position() == WorldPosition{240.0, 3.0, 250.0});
    for (const TeleportEvent& e : fx.events()) {
      if (e.kind == TeleportEventKind::Committed) {
        REQUIRE(e.detail == "caller_accepts_risk");
      }
    }
  }
}

TEST_CASE("teleport capacity measurement: protection centers vs ordinary streaming",
          "[unit][teleport][capacity]") {
  // Streaming capacity test behind the TeleportServiceConfig caps
  // (design review ruling 2: numbers from measurement, not
  // guesses). For each concurrency level N: N large-footprint
  // teleports (1200 m footprint = 25 required chunks each, the
  // realistic worst case for party/vehicle teleports) wait on
  // distinct far destinations while one ordinary center demands a
  // fresh 25-chunk neighborhood, under the shipped default chunk
  // budget (256) with an 8-per-update submission cap so admission
  // fairness and budget pressure are actually exercised. Records
  // updates until the ordinary demand is fully resident and until
  // all teleports complete. The shipped default cap is the
  // largest N whose worst ordinary latency stays within 2x the
  // N=0 baseline (see evidence file
  // docs/evidence/world001b_capacity.txt).
  auto measure = [](int teleports) {
    JobSystem jobs(2);
    jobs.start();
    ProceduralChunkSource source(11);
    PartitionConfig pcfg;
    pcfg.max_loaded_chunks = 256;
    pcfg.max_bytes = 1ull << 30;
    pcfg.max_load_submissions_per_update = 8;
    WorldPartition partition(jobs, source, pcfg);
    auto instance = WorldInstance::create("capacity", 7);
    instance->time().set_max_simulation_steps(1000000);
    // Measure partition capacity, not the service cap: admission
    // caps are lifted here; the shipped defaults are asserted
    // against the result below.
    TeleportServiceConfig measure_config;
    measure_config.max_protection_centers_global = 1000;
    measure_config.max_protection_centers_per_instance = 1000;
    auto service = TeleportService::create(*instance, partition, measure_config);
    REQUIRE(service.ok());

    LoadCenter home;
    home.id = 1;
    home.kind = LoadCenterKind::Player;
    home.position = kHome;
    home.radius_m = 600.0;
    partition.upsert_load_center(home);
    // WORLD-B-A01: accumulate loop outcomes; assert once after
    // the loop so assertion counts do not depend on how many
    // rounds asynchronous streaming needed.
    bool waits_idle = true;
    bool polls_ok = true;
    auto settle = [&] {
      for (int round = 0; round < 60; ++round) {
        partition.update();
        waits_idle = jobs.wait_idle(30.0) && waits_idle;
        partition.poll_completions();
        if (partition.stats().loading == 0) break;
      }
    };
    settle();

    std::vector<TeleportHandle> handles;
    for (int i = 0; i < teleports; ++i) {
      auto obj = instance->create_object(kHome);
      REQUIRE(obj.ok());
      TeleportRequest request;
      request.actor = obj.value();
      request.destination = WorldPosition{10000.0 + 3000.0 * i, 0.0, 250.0};
      request.target_orientation = Quat::identity();
      request.footprint.radius_m = 1200.0;
      request.timeout_seconds = 6000.0;
      request.landing_policy = LandingPolicyKind::CallerAcceptsRisk;
      auto handle = service.value()->request(request);
      REQUIRE(handle.ok());
      handles.push_back(handle.value());
    }
    // Ordinary center appears at the same time, demanding a fresh
    // 25-chunk neighborhood near (-3000, 250).
    LoadCenter ordinary;
    ordinary.id = 2;
    ordinary.kind = LoadCenterKind::Camera;
    ordinary.position = WorldPosition{-3000.0, 0.0, 250.0};
    ordinary.radius_m = 1200.0;
    partition.upsert_load_center(ordinary);

    int ordinary_rounds = -1;
    int teleport_rounds = -1;
    for (int round = 1; round <= 600; ++round) {
      partition.update();
      waits_idle = jobs.wait_idle(30.0) && waits_idle;
      partition.poll_completions();
      partition.update();
      instance->time().advance(0.1);
      service.value()->update();
      if (ordinary_rounds < 0) {
        bool all_loaded = true;
        for (const ChunkCoord coord :
             required_chunks(WorldPosition{-3000.0, 0.0, 250.0}, 1200.0)) {
          if (partition.state(coord) != ChunkState::Loaded) all_loaded = false;
        }
        if (all_loaded) ordinary_rounds = round;
      }
      bool all_done = true;
      for (const TeleportHandle h : handles) {
        auto st = service.value()->poll(h);
        polls_ok = st.ok() && polls_ok;
        if (!st.ok() || !is_terminal(st.value().state)) all_done = false;
      }
      if (all_done && teleport_rounds < 0) teleport_rounds = round;
      if (ordinary_rounds > 0 && (teleports == 0 || teleport_rounds > 0)) break;
    }
    REQUIRE(waits_idle);
    REQUIRE(polls_ok);
    const PartitionStats stats = partition.stats();
    return std::tuple<int, int, std::uint64_t>{ordinary_rounds, teleport_rounds,
                                               stats.deferred_by_budget};
  };

  // Admission interleaving is timing-sensitive, so each level is
  // measured three times and judged by its worst ordinary latency
  // (starvation in any run counts as worst = starved).
  auto measure_worst = [&measure](int teleports) {
    int worst_ordinary = 0;
    int worst_teleport = 0;
    std::uint64_t max_deferred = 0;
    for (int run = 0; run < 3; ++run) {
      const auto result = measure(teleports);
      const int ordinary = std::get<0>(result);
      worst_ordinary = ordinary < 0 ? -1 : std::max(worst_ordinary, ordinary);
      if (worst_ordinary < 0 && ordinary > 0) worst_ordinary = -1;
      worst_teleport = std::max(worst_teleport, std::get<1>(result));
      max_deferred = std::max(max_deferred, std::get<2>(result));
    }
    return std::tuple<int, int, std::uint64_t>{worst_ordinary, worst_teleport,
                                               max_deferred};
  };

  const auto baseline = measure_worst(0);
  REQUIRE(std::get<0>(baseline) > 0);
  WARN("capacity baseline N=0: worst_ordinary_rounds=" << std::get<0>(baseline)
       << " deferred=" << std::get<2>(baseline));
  int chosen = 0;
  for (const int n : {2, 4, 6, 8, 12, 16, 24}) {
    const auto result = measure_worst(n);
    WARN("capacity N=" << n << ": worst_ordinary_rounds=" << std::get<0>(result)
                       << " worst_teleport_rounds=" << std::get<1>(result)
                       << " max_deferred=" << std::get<2>(result));
    // Beyond budget saturation, teleports themselves stop
    // completing (anchors hold the resident budget) and the
    // ordinary center starves — that saturation point is exactly
    // what the cap must stay below. A level qualifies only when
    // every teleport completed AND ordinary latency stayed within
    // 2x baseline.
    if (std::get<1>(result) > 0 && std::get<0>(result) > 0 &&
        std::get<0>(result) <= 2 * std::get<0>(baseline)) {
      chosen = n;
    }
  }
  WARN("capacity chosen cap (largest N within 2x ordinary latency): " << chosen);
  REQUIRE(chosen >= 4);
  // The shipped defaults must not exceed the measured capacity.
  const TeleportServiceConfig defaults;
  REQUIRE(defaults.max_protection_centers_global <=
          static_cast<std::size_t>(chosen));
  REQUIRE(defaults.max_protection_centers_per_instance <=
          static_cast<std::size_t>(chosen));
}
