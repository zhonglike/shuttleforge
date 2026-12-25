// WEFTFORGE world: World Teleport Service runtime (WF-WORLD-001
// Phase B). See teleport_service.h for the host contract and
// docs/reviews/WORLD_001_DESIGN_REVIEW.md for the binding rulings
// implemented here.

#include "weftforge/world/teleport_service.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <mutex>
#include <unordered_map>
#include <utility>

namespace wf::world {
namespace {

// Process-wide protection-center accounting per partition (ruling
// 2: a global cap in addition to the per-instance cap). Keyed by
// partition identity; entries are removed when the count returns
// to zero so a destroyed partition cannot leak accounting.
std::mutex& global_protection_mutex() {
  static std::mutex mutex;
  return mutex;
}
std::unordered_map<const WorldPartition*, std::size_t>& global_protection_counts() {
  static std::unordered_map<const WorldPartition*, std::size_t> counts;
  return counts;
}
std::size_t global_protection_count(const WorldPartition& partition) {
  std::lock_guard<std::mutex> lock(global_protection_mutex());
  const auto it = global_protection_counts().find(&partition);
  return it == global_protection_counts().end() ? 0 : it->second;
}
void global_protection_add(const WorldPartition& partition, std::ptrdiff_t delta) {
  std::lock_guard<std::mutex> lock(global_protection_mutex());
  auto& counts = global_protection_counts();
  std::size_t& value = counts[&partition];
  if (delta < 0 && static_cast<std::size_t>(-delta) > value) {
    value = 0;
  } else {
    value = static_cast<std::size_t>(static_cast<std::ptrdiff_t>(value) + delta);
  }
  if (value == 0) counts.erase(&partition);
}

std::string handle_text(TeleportHandle handle) {
  return "handle " + std::to_string(handle.id);
}

}  // namespace

// --- NullTeleportPhysicsAdapter ------------------------------------

Result<std::unique_ptr<PreparedTeleport>> NullTeleportPhysicsAdapter::prepare(
    const TeleportRequest& request, const WorldPosition& landing) {
  (void)request;
  ++prepare_count_;
  auto prepared = std::make_unique<PreparedTeleport>();
  // No body exists in Phase B: current velocity is unknown to the
  // world layer, so PreserveWorldVelocity cannot be resolved to a
  // concrete value yet (recorded as such, never faked).
  prepared->current_velocity = std::nullopt;
  last_landing_ = landing;
  return Result<std::unique_ptr<PreparedTeleport>>(std::move(prepared));
}

void NullTeleportPhysicsAdapter::commit(
    PreparedTeleport& /*prepared*/,
    const std::optional<Vec3>& applied_velocity,
    const std::optional<Vec3>& applied_angular_velocity,
    const Quat& orientation) {
  ++commit_count_;
  last_velocity_ = applied_velocity;
  last_angular_velocity_ = applied_angular_velocity;
  last_orientation_ = orientation;
}

void NullTeleportPhysicsAdapter::abort(PreparedTeleport& /*prepared*/) {
  ++abort_count_;
}

// --- TeleportService ------------------------------------------------

struct TeleportService::ActiveRequest {
  TeleportHandle handle;
  TeleportRequest request;
  TeleportState state = TeleportState::Requested;
  TeleportFailReason reason = TeleportFailReason::None;
  WorldPosition from;
  WorldPosition landing;
  std::vector<ChunkCoord> required;
  double effective_footprint_m = 0.0;
  FootprintSource footprint_source = FootprintSource::PhaseBCDefault;
  std::uint64_t protection_center_id = 0;  // 0 = none active
  bool protection_counted = false;         // global accounting held
  std::size_t pending_chunks = 0;
  // Last pending count reported via a WaitingForStreaming event;
  // SIZE_MAX forces the first waiting event on entering the state.
  std::size_t last_waiting_event_pending = static_cast<std::size_t>(-1);
  double waited_sim_seconds = 0.0;
  double created_monotonic = 0.0;
  int service_retries_used = 0;
  bool failed_round_observed = false;
  // E-006: commit deferred because landing determination is
  // transiently pending (physics generation not yet published
  // over the resident destination). The next advance goes
  // straight back to QueuedForCommit without re-emitting
  // DestinationReady (streaming readiness did not change).
  bool determination_deferred = false;
  LandingGrade landing_grade = LandingGrade::Unknown;
  std::optional<Vec3> applied_velocity;
  std::optional<Vec3> applied_angular_velocity;
  bool velocity_applied = false;
  Quat applied_orientation{};
  bool orientation_applied = false;
  TeleportAnchorHandle anchor;
  std::string detail;
};

struct TeleportService::AnchorRecord {
  TeleportAnchorHandle handle;
  WorldObjectId actor;
  std::uint64_t center_id = 0;
  WorldPosition destination;
  double created_monotonic = 0.0;
  double expires_monotonic = 0.0;
  bool released = false;
  // An anchor center keeps counting against the protection-center
  // caps until released: conversion must not bypass admission
  // control (ruling 2).
  bool counted = false;
  std::uint64_t ttl_deferrals = 0;
  std::string last_ttl_deferral_reason;
  std::string dependency_state = "not_checked";
};

Result<std::unique_ptr<TeleportService>> TeleportService::create(
    WorldInstance& instance, WorldPartition& partition,
    TeleportServiceConfig config) {
  if (config.max_protection_centers_global == 0 ||
      config.max_protection_centers_per_instance == 0) {
    return make_error(ErrorCode::InvalidArgument,
                      "teleport protection-center caps must be >= 1");
  }
  if (config.max_service_retries < 0) {
    return make_error(ErrorCode::InvalidArgument,
                      "teleport max_service_retries must be >= 0");
  }
  if (!std::isfinite(config.anchor_ttl_seconds)) {
    return make_error(ErrorCode::InvalidArgument,
                      "teleport anchor_ttl_seconds must be finite");
  }
  if (config.protection_priority < 0 || config.protection_priority > 100) {
    return make_error(ErrorCode::InvalidArgument,
                      "teleport protection_priority must be in [0, 100]");
  }
  if (!std::isfinite(config.protection_radius_margin_m) ||
      config.protection_radius_margin_m < 0.0) {
    return make_error(ErrorCode::InvalidArgument,
                      "teleport protection_radius_margin_m must be finite and >= 0");
  }
  return Result<std::unique_ptr<TeleportService>>(
      std::unique_ptr<TeleportService>(new TeleportService(instance, partition, config)));
}

TeleportService::TeleportService(WorldInstance& instance, WorldPartition& partition,
                                 TeleportServiceConfig config)
    : instance_(instance), partition_(partition), config_(config) {
  center_id_cursor_ = config_.protection_center_id_base;
}

TeleportService::~TeleportService() { shutdown(); }

double TeleportService::monotonic_now() const {
  if (monotonic_clock_) return monotonic_clock_();
  return std::chrono::duration<double>(
             std::chrono::steady_clock::now().time_since_epoch())
      .count();
}

void TeleportService::emit(TeleportEvent event) {
  event.sequence = next_sequence_++;
  events_.push_back(std::move(event));
}

void TeleportService::transition(ActiveRequest& req, TeleportState next) {
  // Internal transitions are legal by construction; a failure here
  // is an engine bug, surfaced as a consistency error rather than
  // silently ignored.
  if (Status status = apply_transition(req.state, next); !status.ok()) {
    ++counters_.consistency_errors;
    req.detail = "internal illegal transition: " + status.error().message;
  }
}

Result<TeleportHandle> TeleportService::request(const TeleportRequest& request) {
  if (shut_down_) {
    return make_error(ErrorCode::ShutDown, "teleport service is shut down");
  }
  TeleportValidationContext context;
  context.actor_exists = instance_.find_object(request.actor) != nullptr;
  if (Status status = validate_teleport_request(request, context); !status.ok()) {
    return status.error();
  }
  const auto active = active_by_actor_.find(request.actor);
  if (active != active_by_actor_.end()) {
    const ActiveRequest& existing = *requests_.at(active->second);
    return make_error(
        ErrorCode::AlreadyExists,
        "actor already has active teleport " + handle_text(existing.handle) +
            " (state " + std::to_string(static_cast<int>(existing.state)) +
            ", destination " + std::to_string(existing.request.destination.x) +
            "," + std::to_string(existing.request.destination.z) +
            "); cancel it explicitly before issuing a new request");
  }

  auto req = std::make_unique<ActiveRequest>();
  req->handle = TeleportHandle{next_handle_id_++};
  req->request = request;
  req->from = instance_.find_object(request.actor)->position;
  req->landing = request.destination;
  req->created_monotonic = monotonic_now();
  req->applied_orientation = request.target_orientation;

  std::optional<double> adapter_default;
  if (physics_adapter_ != nullptr) {
    adapter_default = physics_adapter_->default_footprint_m(request.actor);
  }
  req->effective_footprint_m =
      resolve_footprint(request.footprint, adapter_default, req->footprint_source);
  req->required = required_chunks(request.destination, req->effective_footprint_m);
  req->pending_chunks = req->required.size();

  const TeleportHandle handle = req->handle;
  active_by_actor_[request.actor] = handle;
  requests_[handle] = std::move(req);
  ++counters_.requests_total;

  TeleportEvent event;
  event.kind = TeleportEventKind::Requested;
  event.handle = handle;
  event.actor = request.actor;
  event.from = requests_.at(handle)->from;
  event.to = request.destination;
  event.footprint_source = requests_.at(handle)->footprint_source;
  event.footprint_radius_m = requests_.at(handle)->effective_footprint_m;
  event.detail = request.source.empty() ? "requested" : "requested by " + request.source;
  emit(std::move(event));
  return handle;
}

Status TeleportService::cancel(TeleportHandle handle) {
  const auto it = requests_.find(handle);
  if (it == requests_.end()) {
    return make_error(ErrorCode::NotFound, "unknown teleport " + handle_text(handle));
  }
  ActiveRequest& req = *it->second;
  if (is_terminal(req.state)) {
    return make_error(ErrorCode::InvalidArgument,
                      "teleport " + handle_text(handle) + " is already terminal");
  }
  cancel_internal(req, TeleportFailReason::None, "cancelled by caller");
  return ok_status();
}

void TeleportService::cancel_internal(ActiveRequest& req, TeleportFailReason reason,
                                      std::string detail) {
  release_protection(req);
  req.reason = reason;
  req.detail = std::move(detail);
  transition(req, TeleportState::Cancelled);
  ++counters_.cancelled_total;
  TeleportEvent event;
  event.kind = TeleportEventKind::Cancelled;
  event.handle = req.handle;
  event.actor = req.request.actor;
  event.from = req.from;
  event.to = req.request.destination;
  event.reason = reason;
  event.footprint_source = req.footprint_source;
  event.footprint_radius_m = req.effective_footprint_m;
  event.detail = req.detail;
  emit(std::move(event));
  finish_terminal(req);
}

void TeleportService::fail(ActiveRequest& req, TeleportFailReason reason,
                           std::string detail) {
  release_protection(req);
  req.reason = reason;
  req.detail = std::move(detail);
  transition(req, TeleportState::Failed);
  ++counters_.failed_total;
  if (reason == TeleportFailReason::Timeout) ++counters_.timeouts;
  if (reason == TeleportFailReason::DestinationLoadFailed) {
    ++counters_.destination_load_failures;
  }
  if (reason == TeleportFailReason::CommitConsistencyError) {
    ++counters_.consistency_errors;
  }
  TeleportEvent event;
  event.kind = TeleportEventKind::Failed;
  event.handle = req.handle;
  event.actor = req.request.actor;
  event.from = req.from;
  event.to = req.request.destination;
  event.reason = reason;
  event.landing_grade = req.landing_grade;
  event.footprint_source = req.footprint_source;
  event.footprint_radius_m = req.effective_footprint_m;
  event.detail = req.detail;
  emit(std::move(event));
  finish_terminal(req);
}

void TeleportService::finish_terminal(ActiveRequest& req) {
  counters_.protection_wait_total_sim_seconds += req.waited_sim_seconds;
  counters_.protection_wait_max_sim_seconds =
      std::max(counters_.protection_wait_max_sim_seconds, req.waited_sim_seconds);
  const auto it = active_by_actor_.find(req.request.actor);
  if (it != active_by_actor_.end() && it->second == req.handle) {
    active_by_actor_.erase(it);
  }
}

void TeleportService::release_protection(ActiveRequest& req) {
  if (req.protection_center_id != 0) {
    partition_.remove_load_center(req.protection_center_id);
    req.protection_center_id = 0;
  }
  if (req.protection_counted) {
    global_protection_add(partition_, -1);
    req.protection_counted = false;
  }
}

std::uint64_t TeleportService::allocate_center_id() {
  const std::vector<LoadCenter> existing = partition_.load_centers();
  for (int attempt = 0; attempt < 1024; ++attempt) {
    const std::uint64_t candidate = center_id_cursor_++;
    bool used = false;
    for (const LoadCenter& center : existing) {
      if (center.id == candidate) {
        used = true;
        break;
      }
    }
    if (!used) return candidate;
  }
  return 0;
}

bool TeleportService::protection_capacity_available(std::string& rejection) const {
  std::size_t mine = 0;
  for (const auto& [handle, req] : requests_) {
    (void)handle;
    if (req->protection_center_id != 0) ++mine;
  }
  for (const auto& [handle, anchor] : anchors_) {
    (void)handle;
    if (!anchor.released && anchor.center_id != 0) ++mine;
  }
  if (mine >= config_.max_protection_centers_per_instance) {
    rejection = "per-instance protection-center cap reached (" +
                std::to_string(config_.max_protection_centers_per_instance) + ")";
    return false;
  }
  if (global_protection_count(partition_) >= config_.max_protection_centers_global) {
    rejection = "global protection-center cap reached (" +
                std::to_string(config_.max_protection_centers_global) + ")";
    return false;
  }
  return true;
}

std::size_t TeleportService::update() {
  if (shut_down_) return 0;
  // Simulation-clock delta (timeout basis). A restored snapshot may
  // move sim time backwards; clamp to zero so time travel never
  // refunds or charges wait budget spuriously.
  const double sim_now = instance_.time().seconds(ClockDomain::Simulation);
  double sim_dt = 0.0;
  if (sim_primed_) sim_dt = std::max(0.0, sim_now - last_sim_seconds_);
  last_sim_seconds_ = sim_now;
  sim_primed_ = true;

  // Fairness observation: sample ordinary streaming pressure while
  // protection centers are active (ruling 2).
  const PartitionStats pstats = partition_.stats();
  bool any_protection = false;
  for (const auto& [handle, req] : requests_) {
    (void)handle;
    if (req->protection_center_id != 0) any_protection = true;
  }
  if (any_protection) {
    counters_.ordinary_queue_depth_max =
        std::max(counters_.ordinary_queue_depth_max, pstats.queue_depth);
    if (pstats.deferred_by_budget >= last_deferred_by_budget_) {
      counters_.ordinary_deferred_observed +=
          pstats.deferred_by_budget - last_deferred_by_budget_;
    }
  }
  last_deferred_by_budget_ = pstats.deferred_by_budget;

  std::size_t commits = 0;
  // Handle order (map iteration): same-boundary commits are
  // deterministic across runs (locked detail 3).
  for (auto& [handle, req_ptr] : requests_) {
    (void)handle;
    ActiveRequest& req = *req_ptr;
    if (is_terminal(req.state)) continue;
    if (req.state == TeleportState::PreparingDestination ||
        req.state == TeleportState::WaitingForStreaming) {
      req.waited_sim_seconds += sim_dt;
    }
    advance_request(req);
    if (req.state == TeleportState::QueuedForCommit) {
      if (try_commit(req)) ++commits;
    }
  }
  expire_anchors();
  return commits;
}

void TeleportService::advance_request(ActiveRequest& req) {
  // Actor existence is rechecked every boundary: destruction
  // without notify still terminates the request safely.
  if (instance_.find_object(req.request.actor) == nullptr) {
    cancel_internal(req, TeleportFailReason::ActorDestroyed,
                    "actor destroyed while teleport was active");
    return;
  }

  if (req.state == TeleportState::Requested) {
    std::string rejection;
    if (!protection_capacity_available(rejection)) {
      ++counters_.protection_rejections;
      fail(req, TeleportFailReason::ProtectionCapacityExceeded, rejection);
      return;
    }
    const std::uint64_t center_id = allocate_center_id();
    if (center_id == 0) {
      ++counters_.protection_rejections;
      fail(req, TeleportFailReason::ProtectionCapacityExceeded,
           "no free protection-center id in the reserved segment");
      return;
    }
    LoadCenter protection;
    protection.id = center_id;
    protection.kind = LoadCenterKind::Generic;
    protection.position = req.request.destination;
    protection.radius_m =
        req.effective_footprint_m + config_.protection_radius_margin_m;
    protection.priority = config_.protection_priority;
    protection.enabled = true;
    partition_.upsert_load_center(protection);
    req.protection_center_id = center_id;
    req.protection_counted = true;
    global_protection_add(partition_, +1);
    // Deliberately no direct request_load calls: destination
    // chunks load through the protection center's demand in the
    // partition's normal admission path (budget clamp, submission
    // cap, round-robin fairness). Explicit loads would bypass the
    // per-update submission cap, violating design review ruling 2
    // (protection priority must not bypass global streaming
    // budgets or load concurrency).
    transition(req, TeleportState::PreparingDestination);
    TeleportEvent event;
    event.kind = TeleportEventKind::PreparingDestination;
    event.handle = req.handle;
    event.actor = req.request.actor;
    event.from = req.from;
    event.to = req.request.destination;
    event.pending_chunks = req.required.size();
    event.footprint_source = req.footprint_source;
    event.footprint_radius_m = req.effective_footprint_m;
    event.detail = "protection center " + std::to_string(center_id) + " created";
    emit(std::move(event));
  }

  if (req.state == TeleportState::PreparingDestination ||
      req.state == TeleportState::WaitingForStreaming) {
    std::size_t pending = 0;
    bool any_failed = false;
    for (const ChunkCoord coord : req.required) {
      const ChunkState state = partition_.state(coord);
      if (state == ChunkState::Failed) any_failed = true;
      if (state != ChunkState::Loaded) ++pending;
    }
    if (any_failed) {
      if (!req.failed_round_observed) {
        req.failed_round_observed = true;
        if (req.service_retries_used < config_.max_service_retries) {
          ++req.service_retries_used;
          partition_.retry_failed();
          req.failed_round_observed = false;  // next failure is a new round
        } else {
          fail(req, TeleportFailReason::DestinationLoadFailed,
               "destination chunk load failed after " +
                   std::to_string(req.service_retries_used) + " service retries");
          return;
        }
      }
    } else {
      req.failed_round_observed = false;
    }

    if (pending == 0) {
      req.pending_chunks = 0;
      transition(req, TeleportState::QueuedForCommit);
      if (req.determination_deferred) {
        // E-006 retry after a determination-pending deferral:
        // streaming readiness is unchanged, so no second
        // DestinationReady event.
        req.determination_deferred = false;
        return;
      }
      TeleportEvent event;
      event.kind = TeleportEventKind::DestinationReady;
      event.handle = req.handle;
      event.actor = req.request.actor;
      event.from = req.from;
      event.to = req.request.destination;
      event.footprint_source = req.footprint_source;
      event.footprint_radius_m = req.effective_footprint_m;
      event.detail = "destination streaming ready";
      emit(std::move(event));
      return;
    }

    if (req.state == TeleportState::PreparingDestination) {
      transition(req, TeleportState::WaitingForStreaming);
    }
    // Streaming readiness changed: the next readiness
    // transition is a real DestinationReady again.
    req.determination_deferred = false;
    req.pending_chunks = pending;
    if (pending != req.last_waiting_event_pending) {
      req.last_waiting_event_pending = pending;
      TeleportEvent event;
      event.kind = TeleportEventKind::WaitingForStreaming;
      event.handle = req.handle;
      event.actor = req.request.actor;
      event.from = req.from;
      event.to = req.request.destination;
      event.pending_chunks = pending;
      event.footprint_source = req.footprint_source;
      event.footprint_radius_m = req.effective_footprint_m;
      event.detail = "waiting for destination streaming";
      emit(std::move(event));
    }

    if (req.waited_sim_seconds > req.request.timeout_seconds) {
      fail(req, TeleportFailReason::Timeout,
           "destination streaming exceeded timeout of " +
               std::to_string(req.request.timeout_seconds) + " simulation seconds");
      return;
    }
  }
}

bool TeleportService::try_commit(ActiveRequest& req) {
  // ---- prepare: every fallible check happens here ----------------
  const WorldObject* actor = instance_.find_object(req.request.actor);
  if (actor == nullptr) {
    cancel_internal(req, TeleportFailReason::ActorDestroyed,
                    "actor destroyed before commit");
    return false;
  }
  // Readiness recheck: a required chunk may have unloaded while
  // queued. Re-wait instead of failing (design §5 step 1).
  for (const ChunkCoord coord : req.required) {
    if (partition_.state(coord) != ChunkState::Loaded) {
      transition(req, TeleportState::WaitingForStreaming);
      req.pending_chunks = req.required.size();
      return false;
    }
  }
  if (req.protection_center_id == 0 ||
      !partition_.chunk_demanded(chunk_of(req.request.destination))) {
    // Protection demand vanished underneath us: re-wait rather
    // than commit unprotected. (The protection center is re-added
    // by the next PreparingDestination pass only if it was
    // removed; a missing demand with a live center means the host
    // replaced the center set, which is a host contract violation
    // surfaced as a consistency failure.)
    fail(req, TeleportFailReason::CommitConsistencyError,
         "protection center demand missing at commit prepare");
    return false;
  }

  // Landing assessment (ruling 4).
  LandingAssessment assessment;
  assessment.landing = req.request.destination;
  if (landing_provider_ != nullptr) {
    assessment = landing_provider_->assess(req.request, req.request.destination);
  }
  // E-006: determination transiently pending (destination
  // resident, physics generation not yet published over it):
  // re-wait and retry on the next update instead of rejecting.
  // The request timeout still bounds the total wait.
  // CallerAcceptsRisk does not need determination and proceeds.
  if (assessment.determination_pending &&
      req.request.landing_policy != LandingPolicyKind::CallerAcceptsRisk) {
    if (req.waited_sim_seconds > req.request.timeout_seconds) {
      fail(req, TeleportFailReason::Timeout,
           "landing determination still pending after timeout of " +
               std::to_string(req.request.timeout_seconds) +
               " simulation seconds: " + assessment.detail);
      return false;
    }
    req.determination_deferred = true;
    transition(req, TeleportState::WaitingForStreaming);
    req.pending_chunks = 0;
    req.detail = "waiting for landing determination: " + assessment.detail;
    return false;
  }
  switch (req.request.landing_policy) {
    case LandingPolicyKind::RejectIfUnsafe: {
      req.landing_grade = assessment.grade;
      const bool satisfied =
          assessment.grade == LandingGrade::PhysicsValidated ||
          (assessment.grade == LandingGrade::GroundOnly &&
           req.request.ground_only_satisfies_reject_if_unsafe);
      if (!satisfied) {
        fail(req, TeleportFailReason::LandingRejected,
             assessment.grade == LandingGrade::GroundOnly
                 ? "ground_only grade does not satisfy the reject policy: "
                   "object overlap unchecked (set "
                   "ground_only_satisfies_reject_if_unsafe to accept ground "
                   "support only)"
                 : "landing safety cannot be determined (grade unknown)" +
                       (assessment.detail.empty()
                            ? std::string{}
                            : ": " + assessment.detail));
        return false;
      }
      break;
    }
    case LandingPolicyKind::FindSafeLanding:
      if (assessment.grade == LandingGrade::Unknown) {
        req.landing_grade = LandingGrade::Unknown;
        fail(req, TeleportFailReason::LandingRejected,
             assessment.detail.empty()
                 ? "no landing provider can search for a landing (grade unknown)"
                 : assessment.detail);
        return false;
      }
      req.landing_grade = assessment.grade;
      break;
    case LandingPolicyKind::CallerAcceptsRisk:
      req.landing_grade = LandingGrade::CallerAcceptedRisk;
      assessment.landing = req.request.destination;
      assessment.adjusted = false;
      assessment.detail = "caller_accepts_risk";
      break;
  }
  req.landing = assessment.landing;
  if (assessment.adjusted) {
    TeleportEvent event;
    event.kind = TeleportEventKind::LandingAdjusted;
    event.handle = req.handle;
    event.actor = req.request.actor;
    event.from = req.from;
    event.to = req.landing;
    event.landing_grade = req.landing_grade;
    event.footprint_source = req.footprint_source;
    event.footprint_radius_m = req.effective_footprint_m;
    event.detail = assessment.detail;
    emit(std::move(event));
  }

  // Physics prepare (credential). Failure = zero side effects.
  ITeleportPhysicsAdapter& adapter =
      physics_adapter_ != nullptr ? *physics_adapter_ : null_adapter_;
  auto prepared = adapter.prepare(req.request, req.landing);
  if (!prepared.ok()) {
    fail(req, TeleportFailReason::AdapterRejected,
         "physics adapter prepare failed: " + prepared.error().message);
    return false;
  }

  // Resolve velocity against the adapter's knowledge of the
  // current body velocity (E-005: linear and angular halves of
  // the one policy). Preserve/Transform with unknown current
  // stays unresolved (nullopt) instead of inventing a value;
  // the physics adapter still applies the policy against the
  // body's real state at the step boundary.
  const Quat from_orientation =
      prepared.value()->current_orientation.value_or(Quat{});
  std::optional<Vec3> applied_velocity;
  if (prepared.value()->current_velocity.has_value()) {
    applied_velocity = resolve_velocity(
        req.request.velocity_policy, *prepared.value()->current_velocity,
        req.request.set_velocity, from_orientation,
        req.request.target_orientation);
  } else if (req.request.velocity_policy == VelocityPolicyKind::SetVelocity) {
    applied_velocity = req.request.set_velocity;
  } else if (req.request.velocity_policy == VelocityPolicyKind::ClearVelocity) {
    applied_velocity = Vec3{};
  }
  std::optional<Vec3> applied_angular_velocity;
  if (prepared.value()->current_angular_velocity.has_value()) {
    applied_angular_velocity = resolve_velocity(
        req.request.velocity_policy,
        *prepared.value()->current_angular_velocity,
        req.request.set_angular_velocity, from_orientation,
        req.request.target_orientation);
  } else if (req.request.velocity_policy == VelocityPolicyKind::SetVelocity) {
    applied_angular_velocity = req.request.set_angular_velocity;
  } else if (req.request.velocity_policy == VelocityPolicyKind::ClearVelocity) {
    applied_angular_velocity = Vec3{};
  }
  req.applied_velocity = applied_velocity;
  req.applied_angular_velocity = applied_angular_velocity;
  req.velocity_applied = adapter.applies_velocity();
  req.applied_orientation = req.request.target_orientation;
  req.orientation_applied = adapter.applies_orientation();

  // Precompute the center-migration plan so commit performs no
  // fallible lookups.
  const ChunkCoord source_chunk = chunk_of(actor->position);
  const ChunkCoord dest_chunk = chunk_of(req.landing);
  std::optional<LoadCenter> migrated_center;
  const auto bound = actor_centers_.find(req.request.actor);
  if (bound != actor_centers_.end()) {
    for (const LoadCenter& center : partition_.load_centers()) {
      if (center.id == bound->second) {
        migrated_center = center;
        migrated_center->position = req.landing;
        break;
      }
    }
  }
  const bool own_center_covers =
      migrated_center.has_value() &&
      migrated_center->radius_m >= req.effective_footprint_m;

  // ---- commit: only operations prepare proved infallible ---------
  // Order (locked detail 2): world position -> dirty -> physics
  // commit -> center migration -> protection release/anchor ->
  // completion events.
  if (Status status = instance_.set_position(req.request.actor, req.landing);
      !status.ok()) {
    adapter.abort(*prepared.value());
    fail(req, TeleportFailReason::CommitConsistencyError,
         "set_position failed at commit after successful prepare: " +
             status.error().message);
    return false;
  }
  instance_.mark_dirty(source_chunk);
  instance_.mark_dirty(dest_chunk);

  adapter.commit(*prepared.value(), applied_velocity,
                 applied_angular_velocity, req.applied_orientation);

  if (migrated_center.has_value()) {
    partition_.upsert_load_center(*migrated_center);
  }

  TeleportAnchorHandle anchor_handle;
  if (own_center_covers) {
    release_protection(req);
  } else {
    // Convert the protection center into an anchor: the Actor has
    // no covering center of its own at the destination.
    AnchorRecord anchor;
    anchor.handle = TeleportAnchorHandle{next_anchor_id_++};
    anchor.actor = req.request.actor;
    anchor.center_id = req.protection_center_id;
    anchor.destination = req.landing;
    anchor.created_monotonic = monotonic_now();
    anchor.expires_monotonic =
        config_.anchor_ttl_seconds > 0.0
            ? anchor.created_monotonic + config_.anchor_ttl_seconds
            : 0.0;
    anchor_handle = anchor.handle;
    // The center stays in the partition under anchor ownership and
    // keeps counting against the protection-center caps until the
    // anchor is released.
    anchor.counted = req.protection_counted;
    anchors_[anchor.handle] = anchor;
    req.anchor = anchor_handle;
    req.protection_center_id = 0;
    req.protection_counted = false;
  }

  transition(req, TeleportState::Completed);
  ++counters_.completed_total;
  req.detail = "committed";

  TeleportEvent committed;
  committed.kind = TeleportEventKind::Committed;
  committed.handle = req.handle;
  committed.anchor = anchor_handle;
  committed.actor = req.request.actor;
  committed.from = req.from;
  committed.to = req.landing;
  committed.landing_grade = req.landing_grade;
  committed.velocity_policy = req.request.velocity_policy;
  committed.applied_velocity = req.applied_velocity;
  committed.applied_angular_velocity = req.applied_angular_velocity;
  committed.velocity_applied = req.velocity_applied;
  committed.applied_orientation = req.applied_orientation;
  committed.orientation_applied = req.orientation_applied;
  committed.footprint_source = req.footprint_source;
  committed.footprint_radius_m = req.effective_footprint_m;
  committed.detail = assessment.detail.empty() ? "committed" : assessment.detail;
  emit(committed);

  if (anchor_handle.valid()) {
    TeleportEvent anchor_event;
    anchor_event.kind = TeleportEventKind::AnchorCreated;
    anchor_event.handle = req.handle;
    anchor_event.anchor = anchor_handle;
    anchor_event.actor = req.request.actor;
    anchor_event.from = req.from;
    anchor_event.to = req.landing;
    anchor_event.detail =
        "protection center converted to anchor (no covering actor center)";
    emit(std::move(anchor_event));
  }

  TeleportEvent completed;
  completed.kind = TeleportEventKind::Completed;
  completed.handle = req.handle;
  completed.anchor = anchor_handle;
  completed.actor = req.request.actor;
  completed.from = req.from;
  completed.to = req.landing;
  completed.landing_grade = req.landing_grade;
  completed.velocity_policy = req.request.velocity_policy;
  completed.applied_velocity = req.applied_velocity;
  completed.applied_angular_velocity = req.applied_angular_velocity;
  completed.velocity_applied = req.velocity_applied;
  completed.applied_orientation = req.applied_orientation;
  completed.orientation_applied = req.orientation_applied;
  completed.footprint_source = req.footprint_source;
  completed.footprint_radius_m = req.effective_footprint_m;
  completed.detail = "completed";
  emit(std::move(completed));

  finish_terminal(req);
  return true;
}

void TeleportService::notify_actor_destroyed(WorldObjectId actor) {
  const auto active = active_by_actor_.find(actor);
  if (active != active_by_actor_.end()) {
    ActiveRequest& req = *requests_.at(active->second);
    cancel_internal(req, TeleportFailReason::ActorDestroyed,
                    "actor destroyed (notify)");
  }
  for (auto& [handle, anchor] : anchors_) {
    (void)handle;
    if (anchor.actor == actor && !anchor.released) {
      release_anchor_record(anchor, "actor destroyed");
    }
  }
  actor_centers_.erase(actor);
}

Status TeleportService::bind_actor_center(WorldObjectId actor,
                                          std::uint64_t center_id) {
  if (!actor.valid()) {
    return make_error(ErrorCode::InvalidArgument, "bind_actor_center: invalid actor");
  }
  if (center_id == 0) {
    return make_error(ErrorCode::InvalidArgument,
                      "bind_actor_center: center id 0 is invalid");
  }
  actor_centers_[actor] = center_id;
  return ok_status();
}

void TeleportService::unbind_actor_center(WorldObjectId actor) {
  actor_centers_.erase(actor);
}

bool TeleportService::actor_covered_by_own_center(WorldObjectId actor,
                                                  const WorldPosition& pos) const {
  const auto bound = actor_centers_.find(actor);
  if (bound == actor_centers_.end()) return false;
  for (const LoadCenter& center : partition_.load_centers()) {
    if (center.id == bound->second && center.enabled) {
      return chunk_rect_distance(chunk_of(pos), center.position) <= center.radius_m;
    }
  }
  return false;
}

void TeleportService::release_anchor_record(AnchorRecord& anchor, const char* why) {
  if (anchor.released) return;
  anchor.released = true;
  if (anchor.center_id != 0) {
    partition_.remove_load_center(anchor.center_id);
    anchor.center_id = 0;
  }
  if (anchor.counted) {
    global_protection_add(partition_, -1);
    anchor.counted = false;
  }
  TeleportEvent event;
  event.kind = TeleportEventKind::AnchorReleased;
  event.anchor = anchor.handle;
  event.actor = anchor.actor;
  event.to = anchor.destination;
  event.detail = why;
  emit(std::move(event));
}

Status TeleportService::release_anchor(TeleportAnchorHandle handle) {
  const auto it = anchors_.find(handle);
  if (it == anchors_.end()) {
    return make_error(ErrorCode::NotFound,
                      "unknown teleport anchor " + std::to_string(handle.id));
  }
  if (it->second.released) return ok_status();  // idempotent
  release_anchor_record(it->second, "released by caller");
  return ok_status();
}

std::vector<TeleportAnchorInfo> TeleportService::anchors() const {
  std::vector<TeleportAnchorInfo> out;
  for (const auto& [handle, anchor] : anchors_) {
    (void)handle;
    TeleportAnchorInfo info;
    info.handle = anchor.handle;
    info.actor = anchor.actor;
    info.center_id = anchor.center_id;
    info.destination = anchor.destination;
    info.created_monotonic = anchor.created_monotonic;
    info.expires_monotonic = anchor.expires_monotonic;
    info.released = anchor.released;
    info.ttl_deferrals = anchor.ttl_deferrals;
    info.last_ttl_deferral_reason = anchor.last_ttl_deferral_reason;
    info.dependency_state = anchor.dependency_state;
    out.push_back(info);
  }
  return out;
}

void TeleportService::expire_anchors() {
  if (config_.anchor_ttl_seconds <= 0.0) return;
  const double now = monotonic_now();
  for (auto& [handle, anchor] : anchors_) {
    (void)handle;
    if (anchor.released || anchor.expires_monotonic <= 0.0 ||
        now < anchor.expires_monotonic) {
      continue;
    }
    // Holder check before expiry (ruling 3 + stage verdict
    // constraints): dependency must be real — the anchor center
    // must still exist in the partition and actually demand the
    // Actor's current chunk, the Actor must exist, still be at
    // the anchored area, and lack covering protection of its own.
    // Mere record existence never counts as reliance.
    const WorldObject* actor = instance_.find_object(anchor.actor);
    if (actor == nullptr) {
      anchor.dependency_state = "actor_gone";
      ++counters_.anchor_ttl_releases;
      release_anchor_record(anchor, "ttl expired; holder actor gone");
      continue;
    }
    bool center_present = false;
    for (const LoadCenter& center : partition_.load_centers()) {
      if (center.id == anchor.center_id && center.enabled) center_present = true;
    }
    if (!center_present) {
      anchor.dependency_state = "center_missing";
      ++counters_.anchor_ttl_releases;
      release_anchor_record(anchor, "ttl expired; anchor center missing");
      continue;
    }
    if (actor_covered_by_own_center(anchor.actor, actor->position)) {
      anchor.dependency_state = "covered_by_own_center";
      ++counters_.anchor_ttl_releases;
      release_anchor_record(anchor, "ttl expired; actor covered by own center");
      continue;
    }
    bool center_demands_actor_chunk = false;
    for (const std::uint64_t id : partition_.chunk_centers(chunk_of(actor->position))) {
      if (id == anchor.center_id) center_demands_actor_chunk = true;
    }
    const bool still_relying =
        center_demands_actor_chunk &&
        ground_distance(actor->position, anchor.destination) <= kChunkSizeMeters;
    if (!still_relying) {
      anchor.dependency_state = "actor_moved_away";
      ++counters_.anchor_ttl_releases;
      release_anchor_record(anchor, "ttl expired; actor no longer at anchor");
      continue;
    }
    // A legitimate holder still relies on the anchor: defer expiry
    // by one TTL period and say so, instead of dropping protection
    // under a live Actor. Explicit release remains available, and
    // Actor/WorldInstance destruction still force-cleans first.
    anchor.dependency_state = "relying";
    anchor.last_ttl_deferral_reason =
        "actor chunk demanded by anchor center without own-center coverage";
    ++anchor.ttl_deferrals;
    ++counters_.anchor_ttl_deferrals;
    anchor.expires_monotonic = now + config_.anchor_ttl_seconds;
    TeleportEvent event;
    event.kind = TeleportEventKind::AnchorTtlDeferred;
    event.anchor = anchor.handle;
    event.actor = anchor.actor;
    event.to = anchor.destination;
    event.detail = "ttl expired but holder still relies on anchor; deferred (" +
                   anchor.last_ttl_deferral_reason + ")";
    emit(std::move(event));
  }
}

Result<TeleportStatus> TeleportService::poll(TeleportHandle handle) const {
  const auto it = requests_.find(handle);
  if (it == requests_.end()) {
    return make_error(ErrorCode::NotFound, "unknown teleport " + handle_text(handle));
  }
  const ActiveRequest& req = *it->second;
  TeleportStatus status;
  status.handle = req.handle;
  status.state = req.state;
  status.reason = req.reason;
  status.actor = req.request.actor;
  status.from = req.from;
  status.destination = req.request.destination;
  status.landing = req.landing;
  status.pending_chunks = req.pending_chunks;
  status.waited_sim_seconds = req.waited_sim_seconds;
  status.waited_real_seconds =
      std::max(0.0, monotonic_now() - req.created_monotonic);
  status.landing_grade = req.landing_grade;
  status.velocity_policy = req.request.velocity_policy;
  status.applied_velocity = req.applied_velocity;
  status.applied_angular_velocity = req.applied_angular_velocity;
  status.velocity_applied = req.velocity_applied;
  status.applied_orientation = req.applied_orientation;
  status.orientation_applied = req.orientation_applied;
  status.footprint_source = req.footprint_source;
  status.footprint_radius_m = req.effective_footprint_m;
  status.anchor = req.anchor;
  status.detail = req.detail;
  return status;
}

Status TeleportService::forget(TeleportHandle handle) {
  const auto it = requests_.find(handle);
  if (it == requests_.end()) {
    return make_error(ErrorCode::NotFound, "unknown teleport " + handle_text(handle));
  }
  if (!is_terminal(it->second->state)) {
    return make_error(ErrorCode::InvalidArgument,
                      "cannot forget non-terminal teleport " + handle_text(handle));
  }
  requests_.erase(it);
  return ok_status();
}

std::vector<TeleportEvent> TeleportService::drain_events() {
  std::vector<TeleportEvent> out = std::move(events_);
  events_.clear();
  return out;
}

TeleportStats TeleportService::stats() const {
  TeleportStats out = counters_;
  out.active_requests = active_by_actor_.size();
  std::size_t protections = 0;
  for (const auto& [handle, req] : requests_) {
    (void)handle;
    if (req->protection_center_id != 0) ++protections;
  }
  out.protection_centers_active = protections;
  std::size_t anchors_active = 0;
  for (const auto& [handle, anchor] : anchors_) {
    (void)handle;
    if (!anchor.released) ++anchors_active;
  }
  out.anchors_active = anchors_active;
  return out;
}

void TeleportService::shutdown() {
  if (shut_down_) return;
  shut_down_ = true;
  for (auto& [handle, req] : requests_) {
    (void)handle;
    if (!is_terminal(req->state)) {
      cancel_internal(*req, TeleportFailReason::WorldShutDown,
                      "teleport service shut down");
    }
  }
  for (auto& [handle, anchor] : anchors_) {
    (void)handle;
    if (!anchor.released) {
      release_anchor_record(anchor, "world shut down");
    }
  }
}

}  // namespace wf::world
