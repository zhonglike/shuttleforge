// WEFTFORGE physics: PhysicsWorld skeleton (WF-M5-001, ADR-0012).
// Seams only: registries, region reconciliation, step bookkeeping,
// snapshot publication, events, capture/restore. No dynamics yet.

#include "weftforge/physics/physics_world.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <unordered_map>
#include <unordered_set>

#include "rigid_solver_internal.h"
#include "weftforge/core/sha256.h"
#include "weftforge/world/partition.h"

namespace wf::physics {

struct PhysicsWorld::DynamicsState {
  std::vector<std::pair<std::uint64_t, detail::CachedImpulse>> warm_cache;
  std::vector<detail::PersistentPoint> persistent_points;
  SolverMetrics metrics;
  // Cumulative counters merged into metrics at publication.
  std::uint64_t velocity_clamps = 0;
  std::uint64_t ccd_substep_clamps = 0;
  std::uint64_t wakes = 0;
  std::uint64_t sleeps = 0;
  std::uint64_t surface_fallbacks = 0;
  std::uint64_t surface_invalid_samples = 0;
  std::uint64_t surface_stale_samples = 0;
  std::uint64_t surface_revision_wakes = 0;
  std::uint64_t unload_support_wakes = 0;
  std::uint64_t teleport_commits_applied = 0;
  std::uint64_t teleport_commits_dropped = 0;
  std::uint64_t impulses_applied = 0;
  std::uint64_t warm_start_hits = 0;
  std::uint64_t warm_start_misses = 0;
};

namespace {

double elapsed_ms(std::chrono::steady_clock::time_point since) {
  return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() -
                                                   since)
      .count();
}

// CCD feature size: smallest shape dimension a fast body could
// tunnel through (design section 7).
double shape_feature_size(const CookedShape& shape) {
  switch (shape.kind) {
    case ShapeKind::Sphere: return shape.radius;
    case ShapeKind::Capsule: return shape.radius;
    case ShapeKind::Box:
      return std::min({shape.half_extents.x, shape.half_extents.y, shape.half_extents.z});
    case ShapeKind::ConvexHull: {
      const Vec3 half = (shape.bounds.max - shape.bounds.min) * 0.5f;
      return std::min({half.x, half.y, half.z});
    }
    case ShapeKind::Compound: {
      double best = 0.0;
      for (const CookedCompoundChild& child : shape.children) {
        if (!child.shape) continue;
        const double f = shape_feature_size(*child.shape);
        if (f > 0.0 && (best == 0.0 || f < best)) best = f;
      }
      return best;
    }
    default: return 0.0;  // surfaces/planes: no CCD need
  }
}

bool quat_bitwise_equal(const Quat& a, const Quat& b) {
  return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
}

}  // namespace

Status PhysicsWorld::validate_step_seconds(double step_seconds) {
  if (!std::isfinite(step_seconds) || step_seconds < kMinStepSeconds ||
      step_seconds > kMaxStepSeconds) {
    return make_error(ErrorCode::InvalidArgument,
                      "physics step_seconds outside [1/240, 1/30]");
  }
  return ok_status();
}

Status PhysicsWorld::validate_interaction_policy(const CharacterInteractionPolicy& policy) {
  if (!std::isfinite(policy.max_push_impulse_ns) || policy.max_push_impulse_ns < 0.0f) {
    return make_error(ErrorCode::InvalidArgument,
                      "character interaction max_push_impulse_ns must be finite and >= 0");
  }
  return ok_status();
}

ResolvedCharacterInteraction resolve_character_interaction(
    BodyType other_type, bool other_is_character,
    const CharacterInteractionPolicy& effective_dynamic_policy) {
  if (other_is_character) {
    // Character vs character: block (the controller slides), event on.
    return ResolvedCharacterInteraction{CharacterInteractionMode::Block, 0.0f, true};
  }
  if (other_type != BodyType::Dynamic) {
    return ResolvedCharacterInteraction{CharacterInteractionMode::Block, 0.0f, true};
  }
  ResolvedCharacterInteraction resolved;
  resolved.mode = effective_dynamic_policy.mode;
  resolved.impulse_limit_ns = effective_dynamic_policy.mode == CharacterInteractionMode::Push
                                  ? effective_dynamic_policy.max_push_impulse_ns
                                  : 0.0f;
  resolved.emit_event = effective_dynamic_policy.emit_contact_event;
  return resolved;
}

Result<std::unique_ptr<PhysicsWorld>> PhysicsWorld::create(PhysicsWorldConfig config) {
  if (Status status = validate_step_seconds(config.step_seconds); !status) {
    return status.error();
  }
  if (!std::isfinite(config.gravity_y)) {
    return make_error(ErrorCode::InvalidArgument, "physics gravity_y must be finite");
  }
  if (!std::isfinite(config.border_margin_m) || config.border_margin_m < 0.0) {
    return make_error(ErrorCode::InvalidArgument, "physics border_margin_m must be >= 0");
  }
  if (Status status = validate_solver_settings(config.solver); !status) {
    return status.error();
  }
  if (Status status = validate_interaction_policy(config.character_interaction_default);
      !status) {
    return status.error();
  }
  if (Status status = validate_broadphase_config(config.broadphase); !status) {
    return status.error();
  }
  if (Status status = validate_broadphase_filter(config.broadphase_filter); !status) {
    return status.error();
  }
  if (Status status = validate_narrowphase_config(config.narrowphase); !status) {
    return status.error();
  }
  if (config.terrain_body_id_salt == 0) {
    return make_error(ErrorCode::InvalidArgument,
                      "physics terrain_body_id_salt must be nonzero (it namespaces "
                      "derived terrain BodyIds; WF-M5-007 P1)");
  }
  auto world = std::unique_ptr<PhysicsWorld>(new PhysicsWorld(config));
  world->dynamics_ = std::make_unique<DynamicsState>();
  world->solver_active_ = config.solver;
  world->broadphase_config_ = config.broadphase;
  world->broadphase_filter_ = make_broadphase_filter_context(
      config.broadphase_filter.class_mask, config.broadphase_filter.forbidden_pairs);
  world->broadphase_.set_job_system(config.job_system);
  if (config.broadphase_workers > 0) {
    world->broadphase_.set_worker_count(config.broadphase_workers);
  }
  world->broadphase_.set_shape_resolver(
      [world_ptr = world.get()](ShapeHandle handle) {
        return world_ptr->shapes_.cooked_shape(handle);
      });
  world->narrowphase_config_ = config.narrowphase;
  world->narrowphase_.set_job_system(config.job_system);
  if (config.narrowphase_workers > 0) {
    world->narrowphase_.set_worker_count(config.narrowphase_workers);
  }
  world->publish_snapshot();
  world->publish_observatory_reports();
  return world;
}

Status PhysicsWorld::validate_broadphase_filter(const BroadphaseFilterContext& context) {
  if ((context.class_mask & ~kCollisionClassAll) != 0) {
    return make_error(ErrorCode::InvalidArgument,
                      "broadphase filter class mask has unknown bits");
  }
  for (const BroadphasePair& pair : context.forbidden_pairs) {
    if (!pair.a.valid() || !pair.b.valid() || pair.a == pair.b) {
      return make_error(ErrorCode::InvalidArgument,
                        "broadphase forbidden pair has an invalid body id");
    }
  }
  return ok_status();
}

// --- Solver settings and step-size ownership ------------------------------

Status PhysicsWorld::set_solver_settings(const SolverSettings& settings) {
  if (Status status = require_running(); !status) return status;
  if (Status status = validate_solver_settings(settings); !status) return status;
  solver_pending_ = settings;  // applied at the next step boundary
  return ok_status();
}

Status PhysicsWorld::stage_step_change(double new_step_seconds) {
  if (Status status = validate_step_seconds(new_step_seconds); !status) return status;
  pending_step_ = new_step_seconds;
  return ok_status();
}

Status PhysicsWorld::request_step_change(double new_step_seconds) {
  if (Status status = require_running(); !status) return status;
  if (step_coordinated_) {
    return make_error(
        ErrorCode::Unavailable,
        "physics step is owned by the attached FixedStepDriver; change it via "
        "FixedStepDriver::request_step_change so all worlds on the Simulation "
        "clock change together (ADR-0012 section 3)");
  }
  return stage_step_change(new_step_seconds);
}

PhysicsWorld::PhysicsWorld(PhysicsWorldConfig config)
    : config_(config),
      shapes_(ShapeRegistryConfig{config.job_system, config.shape_cache_capacity,
                                  kCollisionCookVersion, config.shape_cache_byte_budget}),
      observatory_(config.observatory_level) {}

PhysicsWorld::~PhysicsWorld() = default;

void PhysicsWorld::shutdown() {
  if (shutdown_) return;
  shutdown_ = true;
  shapes_.shutdown();  // cancels outstanding cooks (bounded wait)
  bodies_.clear();
  for (std::size_t& count : bodies_by_type_) count = 0;
  region_demand_step_.clear();
  region_deferral_since_step_.clear();
  regions_.clear();
  region_runtime_.clear();
  region_static_shapes_.clear();
  region_static_failed_reported_.clear();
  captured_.clear();
  events_.clear();
  teleport_queue_.clear();
  if (dynamics_) { dynamics_->warm_cache.clear(); dynamics_->persistent_points.clear(); }
  broadphase_.reset();
  {
    std::lock_guard<std::mutex> lock(contacts_mutex_);
    contacts_ = std::make_shared<const std::vector<ContactManifold>>();
    contact_index_.clear();
  }
  {
    std::lock_guard<std::mutex> lock(extents_cache_mutex_);
    extents_cache_.clear();
    extents_cache_lru_.clear();
  }
  publish_snapshot();
}

Status PhysicsWorld::require_running() const {
  if (shutdown_) {
    return make_error(ErrorCode::ShutDown, "physics world is shut down");
  }
  return ok_status();
}

void PhysicsWorld::emit(PhysicsEventKind kind, BodyId body, world::ChunkCoord region) {
  events_.push_back(PhysicsEvent{kind, step_index_, body, region});
}

void PhysicsWorld::emit_region(PhysicsEventKind kind, world::ChunkCoord region,
                               int reason, std::size_t count) {
  PhysicsEvent event{kind, step_index_, kInvalidBodyId, region};
  event.region_reason = reason;
  event.region_count = count;
  events_.push_back(event);
}

// --- Region budget / quiescence / Y-rebase (WF-M5-007 P3) ------------------

bool PhysicsWorld::is_terrain_body(BodyId id) const {
  for (const auto& [coord, runtime] : region_runtime_) {
    (void)coord;
    if (runtime.terrain_registered && runtime.terrain_body == id) return true;
  }
  return false;
}

std::size_t PhysicsWorld::count_non_terrain_bodies() const {
  std::size_t count = 0;
  for (const auto& [id, record] : bodies_) {
    (void)record;
    if (!is_terrain_body(id)) ++count;
  }
  return count;
}

std::size_t PhysicsWorld::count_homed_non_terrain_bodies(
    world::ChunkCoord coord) const {
  std::size_t count = 0;
  for (const auto& [id, record] : bodies_) {
    if (world::chunk_of(record.desc.position) != coord) continue;
    if (!is_terrain_body(id)) ++count;
  }
  return count;
}

std::optional<RegionBudgetDeferral> PhysicsWorld::body_budget_refusal(
    world::ChunkCoord home, std::size_t additional_total,
    std::size_t additional_homed) const {
  if (region_budget_.max_bodies_total > 0) {
    const std::size_t occupancy = count_non_terrain_bodies();
    if (occupancy + additional_total > region_budget_.max_bodies_total) {
      RegionBudgetDeferral deferral;
      deferral.coord = home;
      deferral.category = RegionBudgetCategory::BodiesTotal;
      deferral.limit = region_budget_.max_bodies_total;
      deferral.occupancy = occupancy;
      deferral.demand = additional_total;
      deferral.error = make_error(
          ErrorCode::CapacityExceeded,
          "physics body budget exceeded: max_bodies_total=" +
              std::to_string(deferral.limit) + " occupancy=" +
              std::to_string(occupancy) + " demand=" +
              std::to_string(additional_total));
      return deferral;
    }
  }
  if (region_budget_.max_bodies_per_region > 0) {
    const std::size_t occupancy = count_homed_non_terrain_bodies(home);
    if (occupancy + additional_homed >
        region_budget_.max_bodies_per_region) {
      RegionBudgetDeferral deferral;
      deferral.coord = home;
      deferral.category = RegionBudgetCategory::BodiesPerRegion;
      deferral.limit = region_budget_.max_bodies_per_region;
      deferral.occupancy = occupancy;
      deferral.demand = additional_homed;
      deferral.error = make_error(
          ErrorCode::CapacityExceeded,
          "physics body budget exceeded: max_bodies_per_region=" +
              std::to_string(deferral.limit) + " occupancy=" +
              std::to_string(occupancy) + " demand=" +
              std::to_string(additional_homed));
      return deferral;
    }
  }
  return std::nullopt;
}

Status PhysicsWorld::set_region_budget(const RegionBudgetConfig& config) {
  if (Status status = require_running(); !status) return status;
  region_budget_ = config;
  return ok_status();
}

void PhysicsWorld::wake_region_locked(world::ChunkCoord coord,
                                      RegionWakeReason reason) {
  auto it = regions_.find(coord);
  if (it == regions_.end() || it->second.state() != RegionState::Quiescent) {
    return;
  }
  it->second.mark_active();
  ++region_quiescent_wakes_;
  if (auto rt = region_runtime_.find(coord); rt != region_runtime_.end()) {
    if (rt->second.quiescent_since_step != 0) {
      rt->second.quiescent_total_steps +=
          step_index_ - rt->second.quiescent_since_step;
      rt->second.quiescent_since_step = 0;
    }
  }
  emit_region(PhysicsEventKind::RegionWoken, coord, static_cast<int>(reason));
}

Status PhysicsWorld::wake_region(world::ChunkCoord coord) {
  if (Status status = require_running(); !status) return status;
  if (regions_.find(coord) == regions_.end()) {
    return make_error(ErrorCode::NotFound, "physics region is not active");
  }
  wake_region_locked(coord, RegionWakeReason::ExplicitWake);
  return ok_status();
}

void PhysicsWorld::evaluate_quiescence_locked() {
  // Quiescence is a scheduling/observability state only: bodies
  // stay in every published generation, queries and landing
  // validation see identical state, and nothing unregisters.
  // Entry condition (design s.3.2): every island with a homed
  // dynamic is asleep, no homed character is active (input,
  // airborne, or moving), and no teleport commit targets a homed
  // body. Exit is symmetric, plus the immediate API-time wake
  // triggers; a step-end exit here is dynamics-driven
  // (ContactWake).
  std::map<world::ChunkCoord, bool> region_busy;
  std::map<world::ChunkCoord, bool> region_migrated_in;
  std::map<world::ChunkCoord, bool> region_populated;
  for (const auto& [id, record] : bodies_) {
    if (record.desc.type == BodyType::Dynamic) {
      // Quiescence describes a settled population: a region with
      // no homed dynamics or characters stays Active (nothing to
      // schedule-skip, and readiness stays directly observable).
      region_populated[world::chunk_of(record.desc.position)] = true;
      if (!record.desc.sleeping) {
        region_busy[world::chunk_of(record.desc.position)] = true;
      }
    }
    // A body whose origin crossed into this region during the
    // step wakes it as BodyMigratedIn (the migration pass emits
    // BodyMigrated at the next boundary; the wake reason names
    // the cause, not the evaluation point).
    if (record.migration_pending &&
        world::chunk_of(record.desc.position) != record.home_region) {
      region_migrated_in[world::chunk_of(record.desc.position)] = true;
    }
    (void)id;
  }
  for (const auto& [id, character] : characters_) {
    auto body_it = bodies_.find(id);
    if (body_it == bodies_.end()) continue;
    // Activity = input, airborne, or real momentum. The grounded
    // stick component of own_velocity (the motor's -normal
    // press) is not momentum and must not block quiescence.
    double mx = character.own_velocity[0];
    double my = character.own_velocity[1];
    double mz = character.own_velocity[2];
    if (character.grounded) {
      const double nx = character.ground_normal.x;
      const double ny = character.ground_normal.y;
      const double nz = character.ground_normal.z;
      const double dot = mx * nx + my * ny + mz * nz;
      mx -= nx * dot;
      my -= ny * dot;
      mz -= nz * dot;
    }
    const bool active =
        character.input.wish_velocity.x != 0.0f ||
        character.input.wish_velocity.y != 0.0f ||
        character.input.wish_velocity.z != 0.0f ||
        character.input.jump_requested || !character.grounded ||
        mx != 0.0 || my != 0.0 || mz != 0.0;
    region_populated[world::chunk_of(body_it->second.desc.position)] = true;
    if (active) {
      region_busy[world::chunk_of(body_it->second.desc.position)] = true;
    }
  }
  for (const TeleportCommitRequest& request : teleport_queue_) {
    region_busy[world::chunk_of(request.position)] = true;
    if (auto it = bodies_.find(request.body); it != bodies_.end()) {
      region_busy[world::chunk_of(it->second.desc.position)] = true;
    }
  }
  for (auto& [coord, region] : regions_) {
    const bool busy = region_busy.find(coord) != region_busy.end();
    const bool populated = region_populated.find(coord) != region_populated.end();
    if (region.state() == RegionState::Active && !busy && populated) {
      region.mark_quiescent();
      ++region_quiescent_entries_;
      if (auto rt = region_runtime_.find(coord); rt != region_runtime_.end()) {
        rt->second.quiescent_since_step = step_index_;
      }
      emit_region(PhysicsEventKind::RegionQuiescent, coord);
    } else if (region.state() == RegionState::Quiescent && busy) {
      wake_region_locked(coord,
                         region_migrated_in.find(coord) != region_migrated_in.end()
                             ? RegionWakeReason::BodyMigratedIn
                             : RegionWakeReason::ContactWake);
    }
  }
}

std::vector<world::ChunkCoord> PhysicsWorld::evaluate_y_rebase_locked() {
  // Design s.6.6: rebase when the whole awake homed population
  // has left the anchor's precision band. Sleeping-only regions
  // never rebase (no precision consumer). The shift is an exact
  // grid translation of the region origin; world body state is
  // stored in double world coordinates and is untouched.
  std::vector<world::ChunkCoord> rebased;
  for (auto& [coord, region] : regions_) {
    if (!region.static_ready()) continue;
    std::vector<double> awake_y;
    for (const auto& [id, record] : bodies_) {
      if (world::chunk_of(record.desc.position) != coord) continue;
      const bool awake_dynamic =
          record.desc.type == BodyType::Dynamic && !record.desc.sleeping;
      const bool character = characters_.find(id) != characters_.end();
      if (awake_dynamic || character) {
        awake_y.push_back(record.desc.position.y);
      }
    }
    if (awake_y.empty()) continue;
    const double anchor = region.y_anchor();
    bool all_beyond = true;
    for (double y : awake_y) {
      if (std::abs(y - anchor) <= kRegionRebaseThresholdMeters) {
        all_beyond = false;
        break;
      }
    }
    if (!all_beyond) continue;
    std::sort(awake_y.begin(), awake_y.end());
    const double median = awake_y[awake_y.size() / 2];
    const double new_anchor = snap_region_y_anchor(median);
    if (new_anchor == anchor) continue;
    const double delta = region.rebase_y(new_anchor);
    ++region_y_rebases_;
    if (auto rt = region_runtime_.find(coord); rt != region_runtime_.end()) {
      ++rt->second.y_rebases;
    }
    PhysicsEvent event{PhysicsEventKind::RegionRebasedY, step_index_,
                       kInvalidBodyId, coord};
    event.region_value = delta;
    events_.push_back(event);
    rebased.push_back(coord);
  }
  return rebased;
}

// --- Shape registry (WF-M5-002) ------------------------------------------

Result<ShapeHandle> PhysicsWorld::request_shape(const ShapeDesc& desc) {
  if (Status status = require_running(); !status) return status.error();
  return shapes_.request_shape(desc);
}

Status PhysicsWorld::acquire_shape(ShapeHandle handle) {
  if (Status status = require_running(); !status) return status;
  return shapes_.acquire_shape(handle);
}

Status PhysicsWorld::release_shape(ShapeHandle handle) {
  if (Status status = require_running(); !status) return status;
  return shapes_.release_shape(handle);
}

bool PhysicsWorld::shape_registered(ShapeHandle handle) const {
  return shapes_.shape_registered(handle);
}

Result<std::size_t> PhysicsWorld::shape_refcount(ShapeHandle handle) const {
  return shapes_.shape_refcount(handle);
}

Result<ShapeState> PhysicsWorld::shape_state(ShapeHandle handle) const {
  return shapes_.shape_state(handle);
}

Result<std::optional<Error>> PhysicsWorld::shape_error(ShapeHandle handle) const {
  return shapes_.shape_error(handle);
}

Result<std::shared_ptr<const CookedShape>> PhysicsWorld::cooked_shape(
    ShapeHandle handle) const {
  return shapes_.cooked_shape(handle);
}

Status PhysicsWorld::cancel_shape_cook(ShapeHandle handle) {
  if (Status status = require_running(); !status) return status;
  return shapes_.cancel_cook(handle);
}

Status PhysicsWorld::retry_shape_cook(ShapeHandle handle) {
  if (Status status = require_running(); !status) return status;
  return shapes_.retry_cook(handle);
}

Result<ShapeState> PhysicsWorld::wait_shape_ready(ShapeHandle handle,
                                                  double timeout_seconds) {
  return shapes_.wait_ready(handle, timeout_seconds);
}

std::uint32_t PhysicsWorld::shape_cook_version() const { return shapes_.cook_version(); }

Status PhysicsWorld::set_shape_cook_version(std::uint32_t version) {
  if (Status status = require_running(); !status) return status;
  const std::uint32_t previous = shapes_.cook_version();
  if (Status status = shapes_.set_cook_version(version); !status) return status;
  if (version != previous) {
    // Every published manifold references shapes cooked under the
    // old version: all become stale (WF-M5-004 invalidation).
    std::vector<BodyId> ids;
    ids.reserve(bodies_.size());
    for (const auto& [id, record] : bodies_) {
      (void)record;
      ids.push_back(id);
    }
    std::sort(ids.begin(), ids.end());
    for (BodyId id : ids) {
      invalidate_contacts_locked(id, ContactInvalidationReason::ShapeChanged);
    }
    // Shape change wakes dynamics and drops warm-start state
    // (WF-M5-005 wake conditions).
    if (dynamics_) { dynamics_->warm_cache.clear(); dynamics_->persistent_points.clear(); }
    for (BodyId id : ids) wake_record(bodies_.at(id));
  }
  return ok_status();
}

Result<ShapeHandle> PhysicsWorld::recook_shape(ShapeHandle old_handle) {
  if (Status status = require_running(); !status) return status.error();
  return shapes_.recook_shape(old_handle);
}

ShapeRegistryStats PhysicsWorld::shape_registry_stats() const { return shapes_.stats(); }

std::size_t PhysicsWorld::clear_shape_cache() { return shapes_.clear_cache(); }

Result<Vec3> PhysicsWorld::shape_required_half_extents(ShapeHandle handle,
                                                       const Quat& orientation) const {
  return cached_required_half_extents(handle, orientation);
}

// Bounded LRU over (shape, orientation) -> required half extents
// (TD-M5-002-02): arbitrary rotations cannot grow the cache past
// the configured capacity; evictions are counted and reported in
// PhysicsStats. Capacity 0 disables caching.
Result<Vec3> PhysicsWorld::cached_required_half_extents(ShapeHandle handle,
                                                        const Quat& orientation) const {
  const std::size_t capacity = config_.heightfield_extents_cache_capacity;
  ExtentsCacheKey key;
  key.shape = handle;
  if (capacity > 0) {
    const Quat q = orientation.normalized();
    auto bits = [](float value) {
      if (value == 0.0f) value = 0.0f;  // normalize -0
      std::uint32_t out = 0;
      static_assert(sizeof(out) == sizeof(value));
      std::memcpy(&out, &value, sizeof(out));
      return out;
    };
    key.qx = bits(q.x);
    key.qy = bits(q.y);
    key.qz = bits(q.z);
    key.qw = bits(q.w);
    std::lock_guard<std::mutex> lock(extents_cache_mutex_);
    auto it = extents_cache_.find(key);
    if (it != extents_cache_.end()) {
      extents_cache_lru_.splice(extents_cache_lru_.begin(), extents_cache_lru_,
                                it->second.second);
      ++extents_cache_hits_;
      return it->second.first;
    }
    ++extents_cache_misses_;
  }
  auto cooked = shapes_.cooked_shape(handle);
  if (!cooked) return cooked.error();
  auto extents = wf::physics::shape_required_half_extents(*cooked.value(), orientation);
  if (!extents) return extents;
  if (capacity > 0) {
    std::lock_guard<std::mutex> lock(extents_cache_mutex_);
    if (extents_cache_.find(key) == extents_cache_.end()) {
      extents_cache_lru_.push_front(key);
      extents_cache_.emplace(key, std::make_pair(extents.value(), extents_cache_lru_.begin()));
      while (extents_cache_.size() > capacity) {
        const ExtentsCacheKey victim = extents_cache_lru_.back();
        extents_cache_lru_.pop_back();
        extents_cache_.erase(victim);
        ++extents_cache_evictions_;
      }
    }
  }
  return extents;
}

// --- Body registry --------------------------------------------------------

Status PhysicsWorld::validate_body_desc(const BodyDesc& desc,
                                        bool allow_reserved_terrain_id) const {
  if (!desc.id.valid()) {
    return make_error(ErrorCode::InvalidArgument, "body id is invalid");
  }
  if (!allow_reserved_terrain_id && desc.id.high == config_.terrain_body_id_salt) {
    return make_error(ErrorCode::InvalidArgument,
                      "body id is inside the reserved derived-terrain namespace "
                      "(terrain_body_id_salt); ordinary bodies must use IDs "
                      "outside it so derived terrain IDs can never collide "
                      "(WF-M5-007 P1)");
  }
  if (!std::isfinite(desc.position.x) || !std::isfinite(desc.position.y) ||
      !std::isfinite(desc.position.z)) {
    return make_error(ErrorCode::InvalidArgument, "body position must be finite");
  }
  if (Status status = validate_collider_extents(desc.type, desc.collider_half_extents);
      !status) {
    return status;
  }
  if (desc.character && desc.type != BodyType::Kinematic) {
    return make_error(ErrorCode::InvalidArgument,
                      "character bodies must be Kinematic (WEFT BODY is a kinematic "
                      "capsule controller, ADR-0012 section 9)");
  }
  if (desc.character_interaction.has_value()) {
    if (Status status = validate_interaction_policy(desc.character_interaction.value());
        !status) {
      return status;
    }
  }
  // WF-M5-005: solver-consumed material + velocity state must be
  // legal at registration; illegal values never reach the solver.
  if (Status status = validate_physics_material(desc.material); !status) {
    return status;
  }
  if (!std::isfinite(desc.linear_velocity.x) || !std::isfinite(desc.linear_velocity.y) ||
      !std::isfinite(desc.linear_velocity.z) || !std::isfinite(desc.angular_velocity.x) ||
      !std::isfinite(desc.angular_velocity.y) || !std::isfinite(desc.angular_velocity.z)) {
    return make_error(ErrorCode::InvalidArgument, "body velocities must be finite");
  }
  if (!std::isfinite(desc.sleep_timer_seconds) || desc.sleep_timer_seconds < 0.0) {
    return make_error(ErrorCode::InvalidArgument,
                      "body sleep_timer_seconds must be finite and >= 0");
  }
  if (desc.shape.valid()) {
    if (!shapes_.shape_registered(desc.shape)) {
      return make_error(ErrorCode::NotFound,
                        "body shape handle is not registered (no silent substitution)");
    }
    if (desc.shape.version != shapes_.cook_version()) {
      return make_error(ErrorCode::ParseError,
                        "body shape cook version " + std::to_string(desc.shape.version) +
                            " is stale (current " +
                            std::to_string(shapes_.cook_version()) +
                            "); recook required");
    }
    auto state = shapes_.shape_state(desc.shape);
    if (!state) return state.error();
    if (state.value() == ShapeState::Failed) {
      auto error = shapes_.shape_error(desc.shape);
      if (error && error.value().has_value()) return error.value().value();
      return make_error(ErrorCode::Internal, "shape cook failed");
    }
    if (state.value() != ShapeState::Ready) {
      return make_error(ErrorCode::Unavailable,
                        std::string("body shape is not cooked yet (state ") +
                            to_string(state.value()) + ")");
    }
    auto cooked = shapes_.cooked_shape(desc.shape);
    if (!cooked) return cooked.error();
    const CookedShape& shape = *cooked.value();
    if (desc.type == BodyType::Dynamic && shape.kind == ShapeKind::TriangleMesh) {
      return make_error(ErrorCode::InvalidArgument,
                        "dynamic bodies cannot use triangle mesh shapes; use convex "
                        "decomposition (ADR-0012 section 6)");
    }
    if (desc.type == BodyType::Dynamic && shape.kind == ShapeKind::HeightField) {
      return make_error(ErrorCode::InvalidArgument,
                        "dynamic bodies cannot use heightfield shapes (surface shape)");
    }
    if (shape.kind == ShapeKind::Plane && desc.type != BodyType::Static) {
      return make_error(ErrorCode::InvalidArgument,
                        "plane shapes are static-only (unbounded half-space)");
    }
    if (desc.type == BodyType::Dynamic && !shape.mass.valid) {
      return make_error(ErrorCode::InvalidArgument,
                        "dynamic body shape has no mass properties (surface shape)");
    }
    if (desc.type == BodyType::Dynamic) {
      // WF-M5-005: mass/inertia must be solver-grade (positive,
      // finite, invertible) at registration, never a runtime NaN.
      if (!std::isfinite(shape.mass.volume) || shape.mass.volume <= 0.0f) {
        return make_error(ErrorCode::InvalidArgument,
                          "dynamic body shape volume must be positive and finite");
      }
      detail::Mat3d inertia;
      inertia.m[0][0] = shape.mass.inertia[0];
      inertia.m[1][1] = shape.mass.inertia[1];
      inertia.m[2][2] = shape.mass.inertia[2];
      inertia.m[0][1] = inertia.m[1][0] = shape.mass.inertia[3];
      inertia.m[0][2] = inertia.m[2][0] = shape.mass.inertia[4];
      inertia.m[1][2] = inertia.m[2][1] = shape.mass.inertia[5];
      detail::Mat3d inv;
      if (!inertia.inverse_symmetric(inv)) {
        return make_error(ErrorCode::InvalidArgument,
                          "dynamic body shape inertia tensor is singular or non-finite");
      }
    }
    if (shape.kind != ShapeKind::Plane) {
      auto required = wf::physics::shape_required_half_extents(shape, desc.orientation);
      if (!required) return required.error();
      const Vec3 req = required.value();
      const Vec3 declared = desc.collider_half_extents;
      const float req_axes[3] = {req.x, req.y, req.z};
      const float dec_axes[3] = {declared.x, declared.y, declared.z};
      const char* axis_names[3] = {"x", "y", "z"};
      for (int axis = 0; axis < 3; ++axis) {
        const float tolerance = 1e-4f + 1e-5f * req_axes[axis];
        if (req_axes[axis] > dec_axes[axis] + tolerance) {
          return make_error(
              ErrorCode::InvalidArgument,
              std::string("body declared collider bounds are smaller than the shape "
                          "requires on axis ") +
                  axis_names[axis] + " (declared " + std::to_string(dec_axes[axis]) +
                  " m, shape requires " + std::to_string(req_axes[axis]) + " m)");
        }
      }
    }
  }
  return ok_status();
}

Status PhysicsWorld::register_body(const BodyDesc& desc) {
  return register_body_internal(desc, false);
}

Status PhysicsWorld::register_body_internal(const BodyDesc& desc,
                                            bool allow_reserved_terrain_id) {
  if (Status status = require_running(); !status) return status;
  if (bodies_.find(desc.id) != bodies_.end()) {
    return make_error(ErrorCode::AlreadyExists, "body id is already registered");
  }
  // WF-M5-008 P2: after a load, the saved BodyId high-water mark
  // is a floor — post-load registrations never reuse an id from
  // the save lineage (design s.8). Restore paths suppress this
  // check (they re-register the saved ids themselves); derived
  // terrain bodies are exempt (reserved ids).
  if (body_id_high_water_loaded_ && !allow_reserved_terrain_id &&
      !save_bump_suppressed_ && !(body_id_high_water_ < desc.id)) {
    return make_error(ErrorCode::AlreadyExists,
                      "body id " + desc.id.to_string() +
                          " is at or below the loaded save's BodyId high-water mark " +
                          body_id_high_water_.to_string());
  }
  if (Status status = validate_body_desc(desc, allow_reserved_terrain_id); !status) {
    return status;
  }
  // Region body budget (WF-M5-007 P3): derived terrain bodies are
  // region infrastructure and exempt; every other registration is
  // refused by name when a cap binds, never silently dropped.
  if (!allow_reserved_terrain_id) {
    if (auto refusal =
            body_budget_refusal(world::chunk_of(desc.position), 1, 1)) {
      ++body_budget_rejections_;
      return refusal->error;
    }
  }
  if (desc.shape.valid()) {
    if (Status status = shapes_.acquire_shape(desc.shape); !status) return status;
  }
  BodyRecord record;
  record.desc = desc;
  record.home_region = world::chunk_of(desc.position);
  // WF-M5-005 dynamics: mass/inertia from cooked mass properties x
  // material density. Shapeless dynamics are point masses
  // (mass = density x max(declared volume, 1 m^3 reference); they
  // integrate but never contact).
  if (desc.type == BodyType::Dynamic) {
    if (desc.shape.valid()) {
      auto cooked = shapes_.cooked_shape(desc.shape);
      if (cooked) {
        const CookedShape& shape = *cooked.value();
        record.mass_kg = static_cast<double>(shape.mass.volume) * desc.material.density;
        record.com_local = shape.mass.center_of_mass;
        detail::Mat3d inertia;
        const double density = desc.material.density;
        inertia.m[0][0] = shape.mass.inertia[0] * density;
        inertia.m[1][1] = shape.mass.inertia[1] * density;
        inertia.m[2][2] = shape.mass.inertia[2] * density;
        inertia.m[0][1] = inertia.m[1][0] = shape.mass.inertia[3] * density;
        inertia.m[0][2] = inertia.m[2][0] = shape.mass.inertia[4] * density;
        inertia.m[1][2] = inertia.m[2][1] = shape.mass.inertia[5] * density;
        detail::Mat3d inv;
        if (inertia.inverse_symmetric(inv)) {
          for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
              record.inv_inertia_local[static_cast<std::size_t>(i * 3 + j)] = inv.m[i][j];
        }
        record.feature_size_m = shape_feature_size(shape);
      }
    } else {
      const double volume = 8.0 * desc.collider_half_extents.x *
                            desc.collider_half_extents.y * desc.collider_half_extents.z;
      record.mass_kg = desc.material.density * std::max(volume, 1.0);
    }
    record.inv_mass = record.mass_kg > 0.0 ? 1.0 / record.mass_kg : 0.0;
  }
  bodies_.emplace(desc.id, record);
  ++bodies_by_type_[static_cast<std::size_t>(desc.type)];
  // WF-M5-008 P2: track the BodyId high-water mark, retain the
  // shape's canonical bytes for later saves, and mark the home
  // chunk save-dirty (registration is a physics-state mutation).
  if (body_id_high_water_ < desc.id) {
    body_id_high_water_ = desc.id;
  }
  if (desc.shape.valid()) {
    retain_shape_bytes(desc.shape);
  }
  BodyRecord& stored = bodies_.at(desc.id);
  stored.save_home = stored.home_region;
  stored.save_fingerprint = body_save_fingerprint(stored);
  stored.save_fingerprint_valid = true;
  if (!save_bump_suppressed_) {
    bump_save_version(stored.home_region);
  }
  emit(PhysicsEventKind::BodyRegistered, desc.id, record.home_region);
  wake_region_locked(record.home_region, RegionWakeReason::BodyRegistered);
  return ok_status();
}

void PhysicsWorld::wake_record(BodyRecord& record) {
  if (record.desc.type == BodyType::Dynamic && record.desc.sleeping) {
    record.desc.sleeping = false;
    record.desc.sleep_timer_seconds = 0.0;
    if (dynamics_) ++dynamics_->wakes;
    events_.push_back(PhysicsEvent{PhysicsEventKind::BodyWoke, step_index_ + 1,
                                   record.desc.id, record.home_region});
  }
}

void PhysicsWorld::drop_warm_cache_for(BodyId body) {
  if (!dynamics_) return;
  auto& cache = dynamics_->warm_cache;
  // Cache keys are hashes; rebuild filtering needs pair identity,
  // so entries carry no body id: drop conservatively by clearing
  // entries whose key matches any published manifold of the body.
  // (Manifolds are already invalidated by callers before this.)
  std::vector<std::uint64_t> drop;
  {
    std::lock_guard<std::mutex> lock(contacts_mutex_);
    for (const ContactManifold& manifold : *contacts_) {
      if (manifold.pair.a != body && manifold.pair.b != body) continue;
      for (const ContactPoint& point : manifold.points) {
        drop.push_back(detail::warm_cache_key(
            manifold.pair, point.sub_shape_a, point.sub_shape_b,
            point.feature_id, detail::anchor_a_of(point),
            detail::anchor_b_of(point)));
      }
    }
  }
  auto& persistent = dynamics_->persistent_points;
  persistent.erase(std::remove_if(persistent.begin(), persistent.end(),
                                  [&](const detail::PersistentPoint& pp) {
                                    return pp.pair.a == body || pp.pair.b == body;
                                  }),
                   persistent.end());
  if (drop.empty()) return;
  std::sort(drop.begin(), drop.end());
  cache.erase(std::remove_if(cache.begin(), cache.end(),
                             [&](const auto& entry) {
                               return std::binary_search(drop.begin(), drop.end(),
                                                         entry.first);
                             }),
              cache.end());
}

void PhysicsWorld::unregister_locked(BodyId id, ContactInvalidationReason reason) {
  auto it = bodies_.find(id);
  if (it == bodies_.end()) return;
  const ShapeHandle shape = it->second.desc.shape;
  const world::ChunkCoord home = it->second.home_region;
  // WF-M5-008 P2: removal is a physics-state mutation of the home
  // chunk (suppressed during restore rollback, which restores the
  // pre-restore version pair itself).
  if (!save_bump_suppressed_) {
    bump_save_version(home);
  }
  drop_warm_cache_for(id);
  // Old contacts die with the body (WF-M5-004): no manifold may
  // outlive its body in the published set.
  invalidate_contacts_locked(id, reason);
  --bodies_by_type_[static_cast<std::size_t>(it->second.desc.type)];
  bodies_.erase(it);
  if (shape.valid()) {
    (void)shapes_.release_shape(shape);
  }
  emit(PhysicsEventKind::BodyUnregistered, id, home);
  // WF-M5-006: controller state dies with its body (Detached
  // event, no dangling references).
  character_on_body_removed(id);
}

Status PhysicsWorld::unregister_body(BodyId id) {
  if (Status status = require_running(); !status) return status;
  if (bodies_.find(id) == bodies_.end()) {
    return make_error(ErrorCode::NotFound, "body id is not registered");
  }
  unregister_locked(id);
  return ok_status();
}

Status PhysicsWorld::set_body_position(BodyId id, const world::WorldPosition& position) {
  if (Status status = require_running(); !status) return status;
  if (!std::isfinite(position.x) || !std::isfinite(position.y) ||
      !std::isfinite(position.z)) {
    return make_error(ErrorCode::InvalidArgument, "body position must be finite");
  }
  auto it = bodies_.find(id);
  if (it == bodies_.end()) {
    return make_error(ErrorCode::NotFound, "body id is not registered");
  }
  it->second.desc.position = position;
  it->second.migration_pending = true;
  wake_region_locked(world::chunk_of(position),
                     RegionWakeReason::ImpulseOrVelocity);
  // set_body_position is a committed teleport by contract (no
  // prepare phase exists here): old-position manifolds are stale
  // from this moment and are invalidated now; the next step
  // regenerates contacts at the new position.
  drop_warm_cache_for(id);
  invalidate_contacts_locked(id, ContactInvalidationReason::TeleportCommitted);
  wake_record(it->second);
  // WF-M5-006: a direct position write on an attached character
  // is a teleport by contract; ground state is stale from this
  // moment and re-probes at the next character phase (velocity
  // preserved; depenetration applies before movement).
  if (auto cit = characters_.find(id); cit != characters_.end()) {
    cit->second.grounded = false;
    cit->second.slope_contact = false;
    cit->second.ceiling_contact = false;
    cit->second.ground_body = kInvalidBodyId;
  }
  refresh_body_save_fingerprint(it->second);  // WF-M5-008 P2
  return ok_status();
}

Status PhysicsWorld::set_body_orientation(BodyId id, const Quat& orientation) {
  if (Status status = require_running(); !status) return status;
  auto it = bodies_.find(id);
  if (it == bodies_.end()) {
    return make_error(ErrorCode::NotFound, "body id is not registered");
  }
  it->second.desc.orientation = orientation.normalized();
  wake_region_locked(world::chunk_of(it->second.desc.position),
                     RegionWakeReason::ImpulseOrVelocity);
  // A committed orientation edit makes old manifolds stale the
  // same way a position edit does.
  drop_warm_cache_for(id);
  invalidate_contacts_locked(id, ContactInvalidationReason::TeleportCommitted);
  wake_record(it->second);
  // WF-WORLD-001 E-006: an attached character's support geometry
  // changed with the orientation; probe geometry refreshes and
  // ground state re-probes at the next character phase (same
  // contract as set_body_position).
  if (auto cit = characters_.find(id); cit != characters_.end()) {
    cit->second.grounded = false;
    cit->second.slope_contact = false;
    cit->second.ceiling_contact = false;
    cit->second.ground_body = kInvalidBodyId;
    cit->second.edge_support_active = false;
    refresh_character_probe_geometry(id, cit->second);
  }
  refresh_body_save_fingerprint(it->second);  // WF-M5-008 P2
  return ok_status();
}

Result<BodyState> PhysicsWorld::body_state(BodyId id) const {
  auto it = bodies_.find(id);
  if (it == bodies_.end()) {
    return make_error(ErrorCode::NotFound, "body id is not registered");
  }
  const BodyRecord& record = it->second;
  BodyState state;
  state.id = record.desc.id;
  state.type = record.desc.type;
  state.position = record.desc.position;
  state.orientation = record.desc.orientation;
  state.home_region = world::chunk_of(record.desc.position);
  state.shape = record.desc.shape;
  {
    auto region_it = regions_.find(state.home_region);
    state.active = region_it != regions_.end() && region_it->second.static_ready();
  }
  state.persistent = record.desc.persistent;
  state.collider_half_extents = record.desc.collider_half_extents;
  state.registered_region_count =
      regions_overlapped_by(record.desc.position, record.desc.collider_half_extents).size();
  state.character = record.desc.character;
  state.linear_velocity = record.desc.linear_velocity;
  state.angular_velocity = record.desc.angular_velocity;
  state.sleeping = record.desc.sleeping;
  state.mass_kg = record.mass_kg;
  state.sleep_timer_seconds = record.desc.sleep_timer_seconds;
  if (record.desc.shape.valid()) {
    if (auto required =
            shape_required_half_extents(record.desc.shape, record.desc.orientation)) {
      state.shape_half_extents = required.value();
    }
  }
  return state;
}

Result<std::vector<world::ChunkCoord>> PhysicsWorld::body_registered_regions(BodyId id) const {
  auto it = bodies_.find(id);
  if (it == bodies_.end()) {
    return make_error(ErrorCode::NotFound, "body id is not registered");
  }
  return regions_overlapped_by(it->second.desc.position, it->second.desc.collider_half_extents);
}

// --- Character interaction policy -------------------------------------------

Status PhysicsWorld::set_character_interaction_default(
    const CharacterInteractionPolicy& policy) {
  if (Status status = require_running(); !status) return status;
  if (Status status = validate_interaction_policy(policy); !status) return status;
  config_.character_interaction_default = policy;
  return ok_status();
}

Status PhysicsWorld::set_body_character_interaction(
    BodyId id, std::optional<CharacterInteractionPolicy> policy) {
  if (Status status = require_running(); !status) return status;
  auto it = bodies_.find(id);
  if (it == bodies_.end()) {
    return make_error(ErrorCode::NotFound, "body id is not registered");
  }
  if (policy.has_value()) {
    if (Status status = validate_interaction_policy(policy.value()); !status) return status;
  }
  it->second.desc.character_interaction = policy;
  return ok_status();
}

Result<CharacterInteractionPolicy> PhysicsWorld::body_character_interaction(BodyId id) const {
  auto it = bodies_.find(id);
  if (it == bodies_.end()) {
    return make_error(ErrorCode::NotFound, "body id is not registered");
  }
  if (it->second.desc.character_interaction.has_value()) {
    return it->second.desc.character_interaction.value();
  }
  return config_.character_interaction_default;
}

Result<ResolvedCharacterInteraction> PhysicsWorld::resolve_character_interaction_for(
    BodyId other_id) const {
  auto it = bodies_.find(other_id);
  if (it == bodies_.end()) {
    return make_error(ErrorCode::NotFound, "body id is not registered");
  }
  const CharacterInteractionPolicy effective =
      it->second.desc.character_interaction.value_or(config_.character_interaction_default);
  return resolve_character_interaction(it->second.desc.type, it->second.desc.character,
                                       effective);
}

Result<world::ChunkCoord> PhysicsWorld::body_home_region(BodyId id) const {
  auto it = bodies_.find(id);
  if (it == bodies_.end()) {
    return make_error(ErrorCode::NotFound, "body id is not registered");
  }
  return world::chunk_of(it->second.desc.position);
}

// --- Regions ---------------------------------------------------------------

Status PhysicsWorld::create_region_locked(world::ChunkCoord coord, double y_anchor) {
  if (regions_.find(coord) != regions_.end()) {
    return make_error(ErrorCode::AlreadyExists, "physics region is already active");
  }
  regions_.emplace(coord, PhysicsRegion(coord, y_anchor));
  observatory_.record_region_created(coord, step_index_);
  RegionRuntime runtime;
  runtime.activated_step = step_index_;
  runtime.restore_pending = captured_.find(coord) != captured_.end();
  region_runtime_[coord] = runtime;
  emit(PhysicsEventKind::RegionActivated, kInvalidBodyId, coord);
  // Dormant-registered dynamics wake on activation (WF-M5-007 P1
  // sleep-origin rule): they were never simulated, so freezing
  // them while neighbors simulate would be the anomaly. Bodies
  // restored from captured state are registered after this pass
  // and keep their captured sleep state exactly (ADR-0012 s.11).
  for (auto& [id, record] : bodies_) {
    (void)id;
    if (world::chunk_of(record.desc.position) == coord) wake_record(record);
  }
  return ok_status();
}

Status PhysicsWorld::restore_retained_locked(world::ChunkCoord coord,
                                             std::size_t& restored_bodies) {
  restored_bodies = 0;
  auto it = captured_.find(coord);
  if (it == captured_.end()) {
    if (auto rt = region_runtime_.find(coord); rt != region_runtime_.end()) {
      rt->second.restore_pending = false;
    }
    return ok_status();
  }
  PhysicsChunkState state = it->second;
  if (region_faults_.fail_next_restore) {
    region_faults_.fail_next_restore = false;
    ++region_restore_failures_;
    if (auto rt = region_runtime_.find(coord); rt != region_runtime_.end()) {
      rt->second.restore_pending = true;
      rt->second.last_failure =
          make_error(ErrorCode::AllocationFailed,
                     "region restore failed: injected allocation failure");
    }
    return make_error(ErrorCode::AllocationFailed,
                      "region restore failed: injected allocation failure");
  }
  Status status = restore_chunk_state(state);
  if (!status) {
    // Budget deferral is a policy outcome, not a restore failure
    // (WF-M5-007 P3): the state stays retained and named either
    // way, but the failure counter tracks real restore failures.
    if (status.error().code != ErrorCode::CapacityExceeded) {
      ++region_restore_failures_;
    }
    if (auto rt = region_runtime_.find(coord); rt != region_runtime_.end()) {
      rt->second.restore_pending = true;
      rt->second.last_failure = status.error();
    }
    return status;  // captured state retained; retry at next sync
  }
  restored_bodies = state.bodies.size();
  captured_.erase(coord);
  if (auto rt = region_runtime_.find(coord); rt != region_runtime_.end()) {
    rt->second.restore_pending = false;
    rt->second.last_failure = Error{};
  }
  emit_region(PhysicsEventKind::RegionRestored, coord, -1, restored_bodies);
  return ok_status();
}

Status PhysicsWorld::activate_region(world::ChunkCoord coord, double y_anchor) {
  if (Status status = require_running(); !status) return status;
  // Region budget admission (WF-M5-007 P3): explicit activation
  // obeys the same cap as sync admission; existing regions are
  // never evicted to make room.
  if (region_budget_.max_active_regions > 0 &&
      regions_.find(coord) == regions_.end() &&
      regions_.size() >= region_budget_.max_active_regions) {
    ++region_budget_deferrals_;
    observatory_.record_region_deferral(
        coord, step_index_, static_cast<int>(RegionBudgetCategory::ActiveRegions),
        region_budget_.max_active_regions, regions_.size(), 1);
    emit_region(PhysicsEventKind::RegionActivationDeferred, coord,
                static_cast<int>(RegionBudgetCategory::ActiveRegions));
    return make_error(
        ErrorCode::CapacityExceeded,
        "physics region budget exceeded: max_active_regions=" +
            std::to_string(region_budget_.max_active_regions) +
            " occupancy=" + std::to_string(regions_.size()) + " demand=1");
  }
  if (Status status = create_region_locked(coord, y_anchor); !status) return status;
  std::size_t restored = 0;
  // A restore failure leaves the region StaticPending with the
  // captured state retained; the named Status is returned so the
  // failure is never invisible.
  return restore_retained_locked(coord, restored);
}

Result<PhysicsChunkState> PhysicsWorld::capture_locked_result(
    world::ChunkCoord coord) const {
  if (region_faults_.fail_next_capture) {
    region_faults_.fail_next_capture = false;
    return make_error(ErrorCode::AllocationFailed,
                      "chunk physics-state capture failed: injected allocation "
                      "failure");
  }
  return capture_locked(coord);
}

PhysicsChunkState PhysicsWorld::capture_locked(world::ChunkCoord coord) const {
  PhysicsChunkState state;
  state.version = kPhysicsStateVersion;
  state.coord = coord;
  // Reserve the exact homed population up front: vector growth
  // would transiently hold two record buffers and break the
  // S21 save peak bound (design s.15.4).
  std::size_t homed = 0;
  for (const auto& [id, record] : bodies_) {
    (void)id;
    if (record.desc.persistent &&
        world::chunk_of(record.desc.position) == coord) {
      ++homed;
    }
  }
  state.bodies.reserve(homed);
  for (const auto& [id, record] : bodies_) {
    if (!record.desc.persistent) continue;
    // Home is the chunk of the body origin position (ADR-0012 s.5
    // as amended by WF-M5-007): capture is home-only, so a
    // multi-region body is captured exactly once.
    if (world::chunk_of(record.desc.position) != coord) continue;
    PhysicsBodyRecord body;
    body.id = id;
    body.type = record.desc.type;
    body.position = record.desc.position;
    body.orientation = record.desc.orientation;
    body.shape = record.desc.shape;
    body.material = record.desc.material;
    body.filter = record.desc.filter;
    body.linear_velocity = record.desc.linear_velocity;
    body.angular_velocity = record.desc.angular_velocity;
    body.sleeping = record.desc.sleeping;
    body.sleep_timer_seconds = record.desc.sleep_timer_seconds;
    body.collider_half_extents = record.desc.collider_half_extents;
    // The captured orientation may require larger declared bounds
    // than registration did (a settled stack rotates). Widen the
    // captured declaration to cover the captured pose so restore
    // validation (declared >= required at pose) holds; the
    // declaration only ever grows, never shrinks below the
    // registered value.
    if (record.desc.shape.valid()) {
      if (auto required =
              shape_required_half_extents(record.desc.shape, record.desc.orientation);
          required) {
        body.collider_half_extents.x =
            std::max(body.collider_half_extents.x, required.value().x);
        body.collider_half_extents.y =
            std::max(body.collider_half_extents.y, required.value().y);
        body.collider_half_extents.z =
            std::max(body.collider_half_extents.z, required.value().z);
      }
    }
    body.character = record.desc.character;
    body.character_interaction = record.desc.character_interaction;
    if (auto cit = characters_.find(id); cit != characters_.end()) {
      const CharacterRecord& rec = cit->second;
      PhysicsCharacterRecord out;
      out.body = id;
      out.max_speed_mps = rec.config.max_speed_mps;
      out.max_acceleration_mps2 = rec.config.max_acceleration_mps2;
      out.air_acceleration_mps2 = rec.config.air_acceleration_mps2;
      out.jump_speed_mps = rec.config.jump_speed_mps;
      out.gravity_scale = rec.config.gravity_scale;
      out.max_fall_speed_mps = rec.config.max_fall_speed_mps;
      out.max_slope_degrees = rec.config.max_slope_degrees;
      out.step_height_m = rec.config.step_height_m;
      out.snap_distance_m = rec.config.snap_distance_m;
      out.skin_width_m = rec.config.skin_width_m;
      out.mass_kg = rec.config.mass_kg;
      out.max_slide_iterations = rec.config.max_slide_iterations;
      out.stick_speed_mps = rec.config.stick_speed_mps;
      out.wish_velocity = rec.input.wish_velocity;
      out.jump_requested = rec.input.jump_requested;
      out.own_velocity = rec.own_velocity;
      out.actual_velocity = rec.actual_velocity;
      out.carry_velocity = rec.carry_velocity;
      out.grounded = rec.grounded;
      out.slope_contact = rec.slope_contact;
      out.ceiling_contact = rec.ceiling_contact;
      out.stuck = rec.stuck;
      out.ground_body = rec.ground_body;
      out.ground_normal = rec.ground_normal;
      out.ground_slope_degrees = rec.ground_slope_degrees;
      out.ground_surface_type = static_cast<int>(rec.ground_surface_type);
      out.edge_support_active = rec.edge_support_active;
      out.config_applied_step = rec.config_applied_step;
      out.steps_moved = rec.steps_moved;
      out.contacts_total = rec.contacts_total;
      out.pushes_total = rec.pushes_total;
      out.last_push_impulse_ns = rec.last_push_impulse_ns;
      out.depenetration_failures = rec.depenetration_failures;
      out.query_failures = rec.query_failures;
      out.jump_requests_ignored = rec.jump_requests_ignored;
      out.landings = rec.landings;
      out.last_landing_impact_mps = rec.last_landing_impact_mps;
      out.teleports_total = rec.teleports_total;
      out.last_teleport_step = rec.last_teleport_step;
      out.last_teleport_policy = rec.last_teleport_policy;
      out.last_teleport_applied_velocity = rec.last_teleport_applied_velocity;
      out.last_teleport_position = rec.last_teleport_position;
      body.character_state = out;
    }
    state.bodies.push_back(body);
  }
  std::sort(state.bodies.begin(), state.bodies.end(),
            [](const PhysicsBodyRecord& a, const PhysicsBodyRecord& b) { return a.id < b.id; });
  // Warm-start entries homed in this chunk (WF-M5-008 P3):
  // partitioned by the contact pair's first-body home chunk,
  // kept in solver cache order so duplicate-key resolution
  // after restore matches the uninterrupted run.
  if (dynamics_) {
    std::size_t homed_entries = 0;
    for (const auto& [key, cached] : dynamics_->warm_cache) {
      (void)key;
      auto ait = bodies_.find(cached.pair_a);
      if (ait != bodies_.end() &&
          world::chunk_of(ait->second.desc.position) == coord) {
        ++homed_entries;
      }
    }
    state.warm_entries.reserve(homed_entries);
    for (const auto& [key, cached] : dynamics_->warm_cache) {
      auto ait = bodies_.find(cached.pair_a);
      if (ait == bodies_.end() ||
          world::chunk_of(ait->second.desc.position) != coord) {
        continue;
      }
      WarmStartEntry entry;
      entry.key = key;
      entry.normal_impulse = cached.n;
      entry.tangent1_impulse = cached.t1;
      entry.tangent2_impulse = cached.t2;
      entry.surface_revision_a = cached.revision_a;
      entry.surface_revision_b = cached.revision_b;
      state.warm_entries.push_back(entry);
    }
    // Manifold persistence points homed in this chunk, in
    // solver order (their anchors key the warm cache).
    std::size_t homed_points = 0;
    for (const auto& point : dynamics_->persistent_points) {
      auto ait = bodies_.find(point.pair.a);
      if (ait != bodies_.end() &&
          world::chunk_of(ait->second.desc.position) == coord) {
        ++homed_points;
      }
    }
    state.persistent_points.reserve(homed_points);
    for (const auto& point : dynamics_->persistent_points) {
      auto ait = bodies_.find(point.pair.a);
      if (ait == bodies_.end() ||
          world::chunk_of(ait->second.desc.position) != coord) {
        continue;
      }
      PersistentPointRecord rec;
      rec.key = point.key;
      rec.pair_a = point.pair.a;
      rec.pair_b = point.pair.b;
      rec.sub_a = point.sub_a;
      rec.sub_b = point.sub_b;
      rec.feature_id = point.feature_id;
      rec.normal = {point.normal.x, point.normal.y, point.normal.z};
      rec.anchor_a = {point.anchor_a.x, point.anchor_a.y, point.anchor_a.z};
      rec.anchor_b = {point.anchor_b.x, point.anchor_b.y, point.anchor_b.z};
      rec.separation = point.sep0;
      rec.world_anchor_a = {point.pa0.x, point.pa0.y, point.pa0.z};
      rec.world_anchor_b = {point.pb0.x, point.pb0.y, point.pb0.z};
      rec.surface_revision_a = point.revision_a;
      rec.surface_revision_b = point.revision_b;
      state.persistent_points.push_back(rec);
    }
  }
  return state;
}

Result<PhysicsWorld::UnloadOutcome> PhysicsWorld::unload_region_locked(
    world::ChunkCoord coord) {
  auto region_it = regions_.find(coord);
  if (region_it == regions_.end()) {
    return make_error(ErrorCode::NotFound, "physics region is not active");
  }
  const RegionState previous_state = region_it->second.state();
  region_it->second.mark_unloading();
  auto abort = [&](RegionUnloadBlockReason reason, Error error) {
    region_it->second.restore_state(previous_state);
    ++region_unload_blocks_;
    emit_region(PhysicsEventKind::RegionUnloadBlocked, coord,
                static_cast<int>(reason), 0);
    return error;
  };
  // A body with a queued step-boundary teleport commit must still
  // exist when the commit applies at the next step: capturing it
  // into a deactivating source region would unregister it first.
  // The unload blocks (observably) and retries after the commit
  // migrated the body out.
  for (const TeleportCommitRequest& queued : teleport_queue_) {
    auto body_it = bodies_.find(queued.body);
    if (body_it != bodies_.end() &&
        world::chunk_of(body_it->second.desc.position) == coord) {
      return abort(RegionUnloadBlockReason::PendingTeleportCommit,
                   make_error(ErrorCode::Unavailable,
                              "region unload blocked: a homed body has a queued "
                              "teleport commit; retry after the commit applies"));
    }
  }
  // Capture first (hard failure #6: unload must not lose state).
  // Capture failure blocks the unload with the region untouched:
  // nothing unregisters, no non-persistent body is destroyed, and
  // no success event fires.
  auto captured = capture_locked_result(coord);
  if (!captured) {
    ++region_capture_failures_;
    return abort(RegionUnloadBlockReason::CaptureFailed, captured.error());
  }
  // Commit point: from here the unload completes. Disposition by
  // body class in BodyId order (WF-M5-007 P1):
  // - persistent homed: captured above, unregistered;
  // - non-persistent homed: destroyed observably;
  // - derived terrain body: removed with the region, never
  //   captured (terrain is chunk content, re-derived on reload);
  // - coverage-only bodies (homed elsewhere): untouched.
  UnloadOutcome outcome;
  outcome.captured = captured.value();
  // A region unloading with a restore still pending holds a
  // retained capture from its previous life. The fresh capture
  // covers only currently-registered bodies; overwriting the
  // retained state would silently drop the un-restored bodies.
  // Merge: retained records survive unless the fresh capture
  // carries the same BodyId (never reused per contract, so a
  // conflict means the live body supersedes).
  if (auto retained = captured_.find(coord); retained != captured_.end()) {
    std::unordered_set<BodyId, BodyIdHash> fresh_ids;
    for (const PhysicsBodyRecord& body : outcome.captured.bodies) {
      fresh_ids.insert(body.id);
    }
    for (const PhysicsBodyRecord& body : retained->second.bodies) {
      if (fresh_ids.find(body.id) == fresh_ids.end()) {
        outcome.captured.bodies.push_back(body);
      }
    }
    std::sort(outcome.captured.bodies.begin(), outcome.captured.bodies.end(),
              [](const PhysicsBodyRecord& a, const PhysicsBodyRecord& b) {
                return a.id < b.id;
              });
  }
  captured_[coord] = outcome.captured;
  // WF-M5-008 P2: the retained capture is unsaved physics state
  // until a save commits it (unregister bumps below also mark
  // the chunk; this covers the zero-body capture).
  bump_save_version(coord);
  ++chunk_states_captured_;
  emit(PhysicsEventKind::ChunkStateCaptured, kInvalidBodyId, coord);
  BodyId terrain_id = kInvalidBodyId;
  if (auto rt = region_runtime_.find(coord); rt != region_runtime_.end()) {
    terrain_id = rt->second.terrain_body;
  }
  std::vector<BodyId> homed;
  for (const auto& [id, record] : bodies_) {
    if (world::chunk_of(record.desc.position) == coord) homed.push_back(id);
  }
  std::sort(homed.begin(), homed.end());
  for (BodyId id : homed) {
    const bool non_persistent =
        id != terrain_id && !bodies_.at(id).desc.persistent;
    unregister_locked(id, ContactInvalidationReason::RegionUnloaded);
    if (non_persistent) {
      ++outcome.bodies_destroyed_nonpersistent;
      ++bodies_unloaded_destroyed_;
      // The event kind itself is the destruction reason (region
      // unload); region_reason stays -1 (n/a).
      events_.push_back(PhysicsEvent{PhysicsEventKind::BodyUnloadedDestroyed,
                                     step_index_, id, coord});
    }
  }
  release_region_static_shapes(coord);
  region_runtime_.erase(coord);
  regions_.erase(region_it);
  emit(PhysicsEventKind::RegionDeactivated, kInvalidBodyId, coord);
  return outcome;
}

Result<PhysicsChunkState> PhysicsWorld::deactivate_region(world::ChunkCoord coord) {
  if (Status status = require_running(); !status) return status.error();
  auto outcome = unload_region_locked(coord);
  if (!outcome) return outcome.error();
  return outcome.value().captured;
}

bool PhysicsWorld::region_active(world::ChunkCoord coord) const {
  return regions_.find(coord) != regions_.end();
}

Result<RegionState> PhysicsWorld::region_state(world::ChunkCoord coord) const {
  auto it = regions_.find(coord);
  if (it == regions_.end()) {
    return make_error(ErrorCode::NotFound, "physics region is not active");
  }
  return it->second.state();
}

Status PhysicsWorld::assign_region_static_shapes(world::ChunkCoord coord,
                                                 std::vector<ShapeHandle> shapes) {
  if (Status status = require_running(); !status) return status;
  if (regions_.find(coord) == regions_.end()) {
    return make_error(ErrorCode::NotFound, "physics region is not active");
  }
  // Validate everything before acquiring anything (atomic assign).
  for (ShapeHandle handle : shapes) {
    if (!handle.valid() || !shapes_.shape_registered(handle)) {
      return make_error(ErrorCode::NotFound,
                        "region static shape handle is not registered");
    }
    if (handle.version != shapes_.cook_version()) {
      return make_error(ErrorCode::ParseError,
                        "region static shape cook version " +
                            std::to_string(handle.version) + " is stale (current " +
                            std::to_string(shapes_.cook_version()) +
                            "); recook required");
    }
  }
  for (ShapeHandle handle : shapes) {
    if (Status status = shapes_.acquire_shape(handle); !status) return status;
  }
  release_region_static_shapes(coord);
  region_static_shapes_[coord] = std::move(shapes);
  region_static_failed_reported_[coord] = false;
  // A host assignment takes over the region's statics: derived
  // derivation retries stop (a live derived terrain body, if any,
  // remains an ordinary static body until unload).
  if (auto rt = region_runtime_.find(coord); rt != region_runtime_.end()) {
    rt->second.static_derived = false;
    rt->second.derivation_pending = false;
    rt->second.terrain_pending = false;
  }
  wake_region_locked(coord, RegionWakeReason::StaticReassigned);
  return ok_status();
}

Result<std::vector<ShapeHandle>> PhysicsWorld::region_static_shapes(
    world::ChunkCoord coord) const {
  if (regions_.find(coord) == regions_.end()) {
    return make_error(ErrorCode::NotFound, "physics region is not active");
  }
  auto it = region_static_shapes_.find(coord);
  if (it == region_static_shapes_.end()) return std::vector<ShapeHandle>{};
  return it->second;
}

void PhysicsWorld::release_region_static_shapes(world::ChunkCoord coord) {
  auto it = region_static_shapes_.find(coord);
  if (it == region_static_shapes_.end()) return;
  for (ShapeHandle handle : it->second) (void)shapes_.release_shape(handle);
  region_static_shapes_.erase(it);
  region_static_failed_reported_.erase(coord);
}

Status PhysicsWorld::mark_region_static_ready(world::ChunkCoord coord) {
  if (Status status = require_running(); !status) return status;
  auto it = regions_.find(coord);
  if (it == regions_.end()) {
    return make_error(ErrorCode::NotFound, "physics region is not active");
  }
  // WF-M5-007 P1: readiness cannot be asserted past an incomplete
  // restore or a derived terrain body that has not registered —
  // the region becomes collidable only when both are real.
  if (auto rt = region_runtime_.find(coord); rt != region_runtime_.end()) {
    if (rt->second.restore_pending) {
      return make_error(ErrorCode::Unavailable,
                          "region captured-state restore is pending; readiness "
                          "must wait for restore (retry via sync_regions)");
    }
    if (rt->second.terrain_pending) {
      return make_error(ErrorCode::Unavailable,
                          "derived terrain body is not registered yet; readiness "
                          "must come from cook completion, not assertion");
    }
    if (rt->second.derivation_pending) {
      return make_error(ErrorCode::Unavailable,
                          "region static derivation failed; readiness must come "
                          "from a successful derivation, not assertion");
    }
  }
  auto assigned = region_static_shapes_.find(coord);
  if (assigned != region_static_shapes_.end()) {
    for (ShapeHandle handle : assigned->second) {
      auto state = shapes_.shape_state(handle);
      if (!state || state.value() != ShapeState::Ready) {
        return make_error(ErrorCode::Unavailable,
                          "region static shapes are not all cooked; readiness must "
                          "come from cooking, not assertion");
      }
    }
  }
  it->second.mark_static_ready();
  return ok_status();
}

std::vector<world::ChunkCoord> PhysicsWorld::active_regions() const {
  std::vector<world::ChunkCoord> coords;
  coords.reserve(regions_.size());
  for (const auto& [coord, region] : regions_) {
    (void)region;
    coords.push_back(coord);
  }
  return coords;  // std::map order: sorted
}

bool PhysicsWorld::generation_covers_region(world::ChunkCoord coord) const {
  return std::binary_search(generation_regions_.begin(),
                            generation_regions_.end(), coord);
}

Status PhysicsWorld::register_terrain_body_locked(world::ChunkCoord coord) {
  auto rt = region_runtime_.find(coord);
  if (rt == region_runtime_.end() || !rt->second.terrain_pending) {
    return ok_status();
  }
  const ShapeHandle handle = rt->second.terrain_shape;
  auto state = shapes_.shape_state(handle);
  if (!state) return state.error();
  if (state.value() == ShapeState::Failed || state.value() == ShapeState::Cancelled) {
    auto error = shapes_.shape_error(handle);
    if (error && error.value().has_value()) return error.value().value();
    return make_error(ErrorCode::Internal, "derived terrain shape cook failed");
  }
  if (state.value() != ShapeState::Ready) {
    return make_error(ErrorCode::Unavailable,
                      "derived terrain shape is not cooked yet");
  }
  auto required = shape_required_half_extents(handle, Quat::identity());
  if (!required) return required.error();
  BodyDesc desc;
  desc.id = terrain_body_id(coord, config_.terrain_body_id_salt);
  desc.type = BodyType::Static;
  desc.position = world::chunk_origin(coord);  // heightfield grid origin (corner)
  desc.shape = handle;
  desc.persistent = false;  // terrain is chunk content, never captured
  desc.collider_half_extents = required.value();
  if (Status status = register_body_internal(desc, true); !status) return status;
  rt->second.terrain_body = desc.id;
  rt->second.terrain_registered = true;
  rt->second.terrain_pending = false;
  rt->second.last_failure = Error{};
  return ok_status();
}

Status PhysicsWorld::derive_region_statics_locked(world::ChunkCoord coord,
                                                  const world::ChunkContent& content,
                                                  RegionSyncOutcome& outcome) {
  RegionRuntime& runtime = region_runtime_[coord];
  runtime.static_derived = true;
  outcome.phase = RegionSyncPhase::StaticDerivation;
  auto fail = [&](Error error) {
    runtime.derivation_pending = true;
    runtime.last_failure = error;
    ++region_static_failures_;
    if (!region_static_failed_reported_[coord]) {
      region_static_failed_reported_[coord] = true;
      emit(PhysicsEventKind::RegionStaticFailed, kInvalidBodyId, coord);
    }
    return error;
  };
  if (region_faults_.fail_static_derivation) {
    // Sticky until the test clears it: models a persistent
    // allocation failure across every derivation attempt.
    return fail(make_error(ErrorCode::AllocationFailed,
                           "region static derivation failed: injected allocation "
                           "failure"));
  }
  if (content.coord != coord) {
    return fail(make_error(ErrorCode::ParseError,
                           "resident chunk content coord does not match the "
                           "region coord"));
  }
  if (content.height_grid.empty()) {
    // No terrain collision data: zero statics, ready immediately.
    // Chunk resource references carry no collision shape source in
    // ChunkContent, so nothing is fabricated for them.
    runtime.derivation_pending = false;
    runtime.last_failure = Error{};
    return ok_status();
  }
  const std::size_t expected =
      static_cast<std::size_t>(world::kHeightGridSize * world::kHeightGridSize);
  if (content.height_grid.size() != expected) {
    return fail(make_error(ErrorCode::ParseError,
                           "chunk height_grid size " +
                               std::to_string(content.height_grid.size()) + " != " +
                               std::to_string(expected) +
                               "; terrain collision cannot be derived"));
  }
  for (std::size_t i = 0; i < content.height_grid.size(); ++i) {
    if (!std::isfinite(content.height_grid[i])) {
      return fail(make_error(ErrorCode::ParseError,
                             "chunk height_grid has a non-finite height at index " +
                                 std::to_string(i) +
                                 "; terrain collision cannot be derived"));
    }
  }
  ShapeDesc desc;
  desc.kind = ShapeKind::HeightField;
  desc.grid_nx = static_cast<std::uint32_t>(world::kHeightGridSize);
  desc.grid_nz = static_cast<std::uint32_t>(world::kHeightGridSize);
  desc.cell_size = static_cast<float>(world::kChunkSizeMeters /
                                      static_cast<double>(world::kHeightGridSize - 1));
  desc.heights = content.height_grid;
  auto handle = shapes_.request_shape(desc);
  if (!handle) return fail(handle.error());
  if (Status status = assign_region_static_shapes(coord, {handle.value()}); !status) {
    (void)shapes_.release_shape(handle.value());
    return fail(status.error());
  }
  // assign_region_static_shapes cleared the derived flags (host
  // takeover semantics); derivation reasserts ownership here.
  runtime.static_derived = true;
  runtime.derivation_pending = false;
  runtime.terrain_shape = handle.value();
  runtime.terrain_pending = true;
  (void)shapes_.release_shape(handle.value());  // region assignment holds its ref
  if (Status status = register_terrain_body_locked(coord); !status) {
    if (status.error().code == ErrorCode::Unavailable) {
      // Cook still in flight: pending is a state, not a failure.
      runtime.last_failure = Error{};
      return ok_status();
    }
    ++region_static_failures_;
    runtime.last_failure = status.error();
    if (!region_static_failed_reported_[coord]) {
      region_static_failed_reported_[coord] = true;
      emit(PhysicsEventKind::RegionStaticFailed, kInvalidBodyId, coord);
    }
    return status;
  }
  runtime.last_failure = Error{};
  return ok_status();
}

void PhysicsWorld::maybe_activate_region_locked(world::ChunkCoord coord) {
  auto region_it = regions_.find(coord);
  if (region_it == regions_.end() || region_it->second.static_ready()) return;
  auto rt = region_runtime_.find(coord);
  if (rt != region_runtime_.end()) {
    if (rt->second.restore_pending || rt->second.derivation_pending ||
        rt->second.terrain_pending) {
      return;
    }
  }
  auto assigned = region_static_shapes_.find(coord);
  if (assigned != region_static_shapes_.end() && !assigned->second.empty()) {
    for (ShapeHandle handle : assigned->second) {
      auto state = shapes_.shape_state(handle);
      if (!state || state.value() != ShapeState::Ready) return;
    }
  } else {
    // No assigned shapes: only a sync-derived zero-statics region
    // becomes ready on its own. A host-managed region still waits
    // for mark_region_static_ready (readiness by assertion is the
    // documented manual path there, never an automatic one).
    if (rt == region_runtime_.end() || !rt->second.static_derived) return;
  }
  region_it->second.mark_static_ready();
  if (auto rt_it = region_runtime_.find(coord); rt_it != region_runtime_.end()) {
    rt_it->second.static_ready_step = step_index_;
    // WF-M5-009 region lifecycle samples (outside the step;
    // reporting only, never fed back into region decisions).
    ++region_activations_total_;
    const double step_ms = config_.step_seconds * 1000.0;
    if (auto demand = region_demand_step_.find(coord); demand != region_demand_step_.end()) {
      observatory_.record_activation_wait(
          static_cast<double>(step_index_ - demand->second) * step_ms);
      region_demand_step_.erase(demand);
    }
    observatory_.record_static_pending_residency(
        static_cast<double>(step_index_ - rt_it->second.activated_step) * step_ms);
    observatory_.record_region_static_ready(coord, step_index_);
    region_deferral_since_step_.erase(coord);
  }
  emit(PhysicsEventKind::RegionStaticReady, kInvalidBodyId, coord);
}

Result<PhysicsWorld::RegionInfo> PhysicsWorld::region_info(
    world::ChunkCoord coord) const {
  auto it = regions_.find(coord);
  if (it == regions_.end()) {
    return make_error(ErrorCode::NotFound, "physics region is not active");
  }
  RegionInfo info;
  info.coord = coord;
  info.state = it->second.state();
  info.origin = it->second.origin();
  {
    std::unordered_set<int> islands_seen;
    std::unordered_set<int> islands_awake_seen;
    for (const auto& [id, record] : bodies_) {
      (void)id;
      if (world::chunk_of(record.desc.position) == coord) {
        ++info.bodies_homed;
        if (record.desc.type == BodyType::Dynamic) {
          if (!record.desc.sleeping) ++info.bodies_awake;
          if (record.island_index >= 0) {
            islands_seen.insert(record.island_index);
            if (!record.island_sleeping) {
              islands_awake_seen.insert(record.island_index);
            }
          }
        }
      }
      const auto registered = regions_overlapped_by(record.desc.position,
                                                    record.desc.collider_half_extents);
      if (std::find(registered.begin(), registered.end(), coord) != registered.end()) {
        ++info.bodies_registered;
      }
    }
    info.islands_homed = islands_seen.size();
    info.islands_awake = islands_awake_seen.size();
  }
  if (auto rt = region_runtime_.find(coord); rt != region_runtime_.end()) {
    info.terrain_registered = rt->second.terrain_registered;
    info.restore_pending = rt->second.restore_pending;
    info.last_failure = rt->second.last_failure;
    info.activated_step = rt->second.activated_step;
    info.static_ready_step = rt->second.static_ready_step;
    info.quiescent_since_step = rt->second.quiescent_since_step;
    info.quiescent_total_steps = rt->second.quiescent_total_steps;
    info.y_rebases = rt->second.y_rebases;
  }
  info.generation_covered = generation_covers_region(coord);
  return info;
}

std::vector<PhysicsWorld::RegionInfo> PhysicsWorld::region_infos() const {
  std::vector<RegionInfo> infos;
  for (const auto& [coord, region] : regions_) {
    (void)region;
    if (auto info = region_info(coord)) infos.push_back(info.value());
  }
  return infos;
}

Result<RegionSyncReport> PhysicsWorld::sync_regions(
    const world::WorldPartition& partition) {
  if (Status status = require_running(); !status) return status.error();
  if (sync_in_progress_) {
    return make_error(ErrorCode::Unavailable,
                      "nested sync_regions rejected: a region sync is already in "
                      "progress");
  }
  sync_in_progress_ = true;
  struct SyncGuard {
    bool& flag;
    ~SyncGuard() { flag = false; }
  } guard{sync_in_progress_};
  if (region_faults_.during_sync) {
    auto hook = std::move(region_faults_.during_sync);
    region_faults_.during_sync = nullptr;
    hook();
  }

  const auto sync_started = std::chrono::steady_clock::now();
  RegionSyncReport report;
  report.step_index = step_index_;
  const std::vector<world::ChunkCoord> loaded = partition.loaded_chunks();
  const std::unordered_set<world::ChunkCoord, world::ChunkCoordHash> resident(
      loaded.begin(), loaded.end());

  // Budget admission (WF-M5-007 P3, design s.7): existing regions
  // are never evicted; candidates (resident, no region yet) sort
  // by (highest demanding center priority desc, ChunkCoord asc).
  // Teleport protection centers carry their service priority, so
  // protection demand wins admission over ambient demand. The
  // decision depends only on sync inputs (residency, priorities,
  // coords) — reproducible across worker counts.
  std::unordered_set<world::ChunkCoord, world::ChunkCoordHash> budget_deferred;
  std::map<world::ChunkCoord, RegionBudgetDeferral> budget_deferrals;
  if (region_budget_.max_active_regions > 0) {
    std::map<std::uint64_t, int> center_priority;
    for (const world::LoadCenter& center : partition.load_centers()) {
      center_priority[center.id] = center.priority;
    }
    struct Candidate {
      world::ChunkCoord coord;
      int priority = -1;
    };
    std::vector<Candidate> candidates;
    for (world::ChunkCoord coord : loaded) {
      if (regions_.find(coord) != regions_.end()) continue;
      Candidate candidate;
      candidate.coord = coord;
      for (std::uint64_t center_id : partition.chunk_centers(coord)) {
        auto it = center_priority.find(center_id);
        if (it != center_priority.end()) {
          candidate.priority = std::max(candidate.priority, it->second);
        }
      }
      candidates.push_back(candidate);
    }
    std::sort(candidates.begin(), candidates.end(),
              [](const Candidate& a, const Candidate& b) {
                if (a.priority != b.priority) return a.priority > b.priority;
                return a.coord < b.coord;
              });
    const std::size_t occupancy = regions_.size();
    const std::size_t slots =
        occupancy < region_budget_.max_active_regions
            ? region_budget_.max_active_regions - occupancy
            : 0;
    for (std::size_t i = slots; i < candidates.size(); ++i) {
      const Candidate& candidate = candidates[i];
      RegionBudgetDeferral deferral;
      deferral.coord = candidate.coord;
      deferral.category = RegionBudgetCategory::ActiveRegions;
      deferral.limit = region_budget_.max_active_regions;
      deferral.occupancy = occupancy;
      deferral.demand = candidates.size();
      deferral.center_priority = candidate.priority;
      deferral.error = make_error(
          ErrorCode::CapacityExceeded,
          "physics region budget exceeded: max_active_regions=" +
              std::to_string(deferral.limit) + " occupancy=" +
              std::to_string(occupancy) + " demand=" +
              std::to_string(candidates.size()));
      budget_deferred.insert(candidate.coord);
      budget_deferrals[candidate.coord] = deferral;
    }
  }

  // WF-M5-009 region lifecycle clocks (reporting only): demand
  // starts at the first sync where a resident chunk's region is
  // not yet Active; deferral clocks start at the first budget
  // refusal. Both clear on activation or when demand departs.
  for (world::ChunkCoord coord : loaded) {
    const auto region_it = regions_.find(coord);
    const bool active = region_it != regions_.end() && region_it->second.static_ready();
    if (!active && region_demand_step_.find(coord) == region_demand_step_.end()) {
      region_demand_step_[coord] = step_index_;
      observatory_.record_region_demand(coord, step_index_);
    }
  }
  for (auto it = region_demand_step_.begin(); it != region_demand_step_.end();) {
    if (resident.find(it->first) == resident.end()) {
      observatory_.record_region_departed(it->first, step_index_);
      it = region_demand_step_.erase(it);
    } else {
      ++it;
    }
  }
  for (world::ChunkCoord coord : budget_deferred) {
    if (region_deferral_since_step_.find(coord) == region_deferral_since_step_.end()) {
      region_deferral_since_step_[coord] = step_index_;
      observatory_.record_anomaly(AnomalyKind::RegionBudgetDeferral, step_index_,
                                  kInvalidBodyId, coord,
                                  static_cast<int>(PhysicsStage::RegionSync), 1);
    }
    if (auto deferral = budget_deferrals.find(coord); deferral != budget_deferrals.end()) {
      observatory_.record_region_deferral(
          coord, step_index_, static_cast<int>(deferral->second.category),
          deferral->second.limit, deferral->second.occupancy, deferral->second.demand);
    }
  }
  for (auto it = region_deferral_since_step_.begin();
       it != region_deferral_since_step_.end();) {
    if (budget_deferred.find(it->first) == budget_deferred.end() &&
        resident.find(it->first) == resident.end()) {
      it = region_deferral_since_step_.erase(it);
    } else {
      ++it;
    }
  }

  auto record_failure = [&](RegionSyncOutcome& outcome, RegionSyncPhase phase,
                            const Error& error) {
    outcome.phase = phase;
    outcome.error = error;
    RegionSyncFailure failure;
    failure.coord = outcome.coord;
    failure.phase = phase;
    failure.error = error;
    failure.committed = outcome.committed;
    failure.captured_state_retained =
        captured_.find(outcome.coord) != captured_.end();
    outcome.captured_state_retained = failure.captured_state_retained;
    report.failures.push_back(failure);
  };

  // Activations + pending-work retries, ChunkCoord order.
  for (world::ChunkCoord coord : loaded) {
    const bool existed = regions_.find(coord) != regions_.end();
    RegionSyncOutcome outcome;
    outcome.coord = coord;
    outcome.phase = RegionSyncPhase::ActivationPrepare;
    if (budget_deferred.find(coord) != budget_deferred.end()) {
      // Budget refusal is a policy outcome (design s.10): named
      // and reported, never a sync failure, never silent. The
      // region stays absent; homed bodies stay dormant.
      const RegionBudgetDeferral& deferral = budget_deferrals.at(coord);
      outcome.budget_deferred = true;
      outcome.error = deferral.error;
      outcome.captured_state_retained =
          captured_.find(coord) != captured_.end();
      report.deferred_budget.push_back(coord);
      report.budget_deferrals.push_back(deferral);
      ++region_budget_deferrals_;
      emit_region(PhysicsEventKind::RegionActivationDeferred, coord,
                  static_cast<int>(deferral.category));
      report.outcomes.push_back(outcome);
      continue;
    }
    if (!existed) {
      auto content = partition.chunk_content(coord);
      if (!content.has_value()) {
        record_failure(outcome, RegionSyncPhase::ActivationPrepare,
                       make_error(ErrorCode::Unavailable,
                                  "resident chunk has no content to derive "
                                  "region statics from"));
        report.outcomes.push_back(outcome);
        continue;
      }
      double y_anchor = 0.0;
      if (!content->height_grid.empty()) {
        std::vector<float> heights = content->height_grid;
        const std::size_t mid = heights.size() / 2;
        std::nth_element(heights.begin(),
                         heights.begin() + static_cast<std::ptrdiff_t>(mid),
                         heights.end());
        if (std::isfinite(heights[mid])) y_anchor = static_cast<double>(heights[mid]);
      }
      if (Status status = create_region_locked(coord, y_anchor); !status) {
        record_failure(outcome, RegionSyncPhase::ActivationPrepare, status.error());
        report.outcomes.push_back(outcome);
        continue;
      }
      outcome.committed = true;  // region creation committed (StaticPending)
      report.activated.push_back(coord);
      if (Status status = derive_region_statics_locked(coord, content.value(), outcome);
          !status) {
        record_failure(outcome, RegionSyncPhase::StaticDerivation, status.error());
      }
    } else {
      // Retry pending derivation / terrain registration. A region
      // created outside sync with no statics yet also derives here:
      // sync is the authoritative residency reconciliation.
      RegionRuntime& runtime = region_runtime_[coord];
      const bool needs_derivation =
          runtime.derivation_pending ||
          (!runtime.static_derived && !runtime.terrain_registered &&
           region_static_shapes_.find(coord) == region_static_shapes_.end());
      if (needs_derivation) {
        auto content = partition.chunk_content(coord);
        if (!content.has_value()) {
          record_failure(outcome, RegionSyncPhase::StaticDerivation,
                         make_error(ErrorCode::Unavailable,
                                    "resident chunk content unavailable for "
                                    "static derivation retry"));
        } else if (Status status =
                       derive_region_statics_locked(coord, content.value(), outcome);
                   !status) {
          record_failure(outcome, RegionSyncPhase::StaticDerivation, status.error());
        }
      } else if (runtime.terrain_pending) {
        if (Status status = register_terrain_body_locked(coord); !status) {
          if (status.error().code != ErrorCode::Unavailable) {
            ++region_static_failures_;
            runtime.last_failure = status.error();
            record_failure(outcome, RegionSyncPhase::StaticDerivation,
                           status.error());
          }
        }
      }
      outcome.committed = true;  // region already existed; retries are additive
    }
    // Restore (activation + retry share this path).
    {
      std::size_t restored = 0;
      if (Status status = restore_retained_locked(coord, restored); !status) {
        if (status.error().code == ErrorCode::CapacityExceeded) {
          // Restore deferred whole by the body budget (P3): the
          // region stays StaticPending, captured state retained.
          outcome.budget_deferred = true;
          outcome.error = status.error();
          outcome.phase = RegionSyncPhase::Restore;
          std::size_t demand = 0;
          std::size_t homed_demand = 0;
          if (auto cap = captured_.find(coord); cap != captured_.end()) {
            demand = cap->second.bodies.size();
            for (const PhysicsBodyRecord& body : cap->second.bodies) {
              if (world::chunk_of(body.position) == coord) ++homed_demand;
            }
          }
          RegionBudgetDeferral deferral =
              body_budget_refusal(coord, demand, homed_demand)
                  .value_or(RegionBudgetDeferral{});
          deferral.coord = coord;
          deferral.error = status.error();
          report.budget_deferrals.push_back(deferral);
          ++region_budget_deferrals_;
          emit_region(PhysicsEventKind::RegionActivationDeferred, coord,
                      static_cast<int>(deferral.category));
        } else {
          record_failure(outcome, RegionSyncPhase::Restore, status.error());
        }
      } else if (restored > 0) {
        outcome.restored = true;
        outcome.bodies_restored = restored;
        report.bodies_restored += restored;
      }
    }
    maybe_activate_region_locked(coord);
    if (auto region_it = regions_.find(coord); region_it != regions_.end()) {
      outcome.static_pending = !region_it->second.static_ready();
      if (region_it->second.static_ready()) {
        outcome.phase = RegionSyncPhase::ActivationCommit;
      }
    }
    if (auto rt = region_runtime_.find(coord); rt != region_runtime_.end()) {
      outcome.terrain_registered = rt->second.terrain_registered;
    }
    outcome.captured_state_retained = captured_.find(coord) != captured_.end();
    report.outcomes.push_back(outcome);
  }

  // Deactivations, ChunkCoord order (map order).
  std::vector<world::ChunkCoord> to_deactivate;
  for (const auto& [coord, region] : regions_) {
    (void)region;
    if (resident.find(coord) == resident.end()) to_deactivate.push_back(coord);
  }
  for (world::ChunkCoord coord : to_deactivate) {
    RegionSyncOutcome outcome;
    outcome.coord = coord;
    outcome.phase = RegionSyncPhase::UnloadPrepare;
    auto unload = unload_region_locked(coord);
    if (!unload) {
      const bool pending_commit =
          unload.error().code == ErrorCode::Unavailable;
      RegionUnloadBlock block;
      block.coord = coord;
      block.reason = pending_commit
                         ? RegionUnloadBlockReason::PendingTeleportCommit
                         : RegionUnloadBlockReason::CaptureFailed;
      block.error = unload.error();
      block.captured_state_retained = captured_.find(coord) != captured_.end();
      report.unload_blocked.push_back(block);
      record_failure(outcome,
                     pending_commit ? RegionSyncPhase::UnloadPrepare
                                    : RegionSyncPhase::Capture,
                     unload.error());
      outcome.static_pending = regions_.find(coord) != regions_.end() &&
                               !regions_.at(coord).static_ready();
      report.outcomes.push_back(outcome);
      continue;
    }
    outcome.phase = RegionSyncPhase::UnloadCommit;
    outcome.committed = true;
    outcome.bodies_captured = unload.value().captured.bodies.size();
    outcome.bodies_destroyed_nonpersistent =
        unload.value().bodies_destroyed_nonpersistent;
    outcome.captured_state_retained = true;
    report.bodies_captured += outcome.bodies_captured;
    report.bodies_destroyed_nonpersistent +=
        outcome.bodies_destroyed_nonpersistent;
    report.deactivated.push_back(coord);
    report.outcomes.push_back(outcome);
  }

  // Y-rebase evaluation for surviving regions (design s.5.1
  // step 4; also evaluated at step boundaries in step_once).
  report.rebased_y = evaluate_y_rebase_locked();

  report.regions_present = regions_.size();
  for (const auto& [coord, region] : regions_) {
    (void)coord;
    switch (region.state()) {
      case RegionState::Active: ++report.regions_active; break;
      case RegionState::StaticPending: ++report.regions_static_pending; break;
      case RegionState::Quiescent:
        ++report.regions_active;  // collidable (design s.3.1)
        ++report.regions_quiescent;
        break;
      case RegionState::Unloading: break;  // transient; never resting
    }
  }
  region_last_sync_ms_ = elapsed_ms(sync_started);
  return report;
}

std::optional<PhysicsChunkState> PhysicsWorld::take_captured_state(world::ChunkCoord coord) {
  auto it = captured_.find(coord);
  if (it == captured_.end()) return std::nullopt;
  PhysicsChunkState state = std::move(it->second);
  captured_.erase(it);
  // The host took ownership of re-supplying state: restore is no
  // longer pending on the physics side.
  if (auto rt = region_runtime_.find(coord); rt != region_runtime_.end()) {
    rt->second.restore_pending = false;
  }
  return state;
}

// --- Stepping and snapshots --------------------------------------------------

void PhysicsWorld::step_once() {
  if (shutdown_) return;
  // WF-M5-008 P2: a save may not begin mid-step (design s.15.1).
  in_step_ = true;
  struct StepGuard {
    bool& flag;
    PhysicsWorld& world;
    ~StepGuard() {
      flag = false;
      std::lock_guard<std::mutex> lock(world.accounting_mutex_);
      world.accounting_stepping_ = false;
    }
  } step_guard{in_step_, *this};
  {
    // Report calls arriving from here on return the last
    // published observatory reports (WF-M5-009 P3). Taking
    // the mutex here also waits out any live report compute
    // in progress on another thread.
    std::lock_guard<std::mutex> lock(accounting_mutex_);
    accounting_stepping_ = true;
  }
  // Solver settings take effect at the step boundary: the step now
  // executing uses the new values (ADR-0012 section 10).
  if (solver_pending_.has_value()) {
    solver_active_ = solver_pending_.value();
    solver_pending_.reset();
    solver_applied_step_ = step_index_ + 1;
    ++solver_settings_changes_;
    // The event carries the step the new settings govern (the step
    // now executing), not the previously completed step index.
    events_.push_back(PhysicsEvent{PhysicsEventKind::SolverSettingsChanged,
                                   solver_applied_step_, kInvalidBodyId,
                                   world::ChunkCoord{}});
  }
  // Shape cook lifecycle at the step boundary: completions,
  // deferred frees, shape events, region static readiness.
  process_shape_boundary();
  // Body migration in BodyId order (deterministic event order).
  std::vector<BodyId> ids;
  ids.reserve(bodies_.size());
  for (const auto& [id, record] : bodies_) {
    (void)record;
    ids.push_back(id);
  }
  std::sort(ids.begin(), ids.end());
  for (BodyId id : ids) {
    BodyRecord& record = bodies_.at(id);
    const world::ChunkCoord home = world::chunk_of(record.desc.position);
    if (record.migration_pending && home != record.home_region) {
      record.home_region = home;
      ++bodies_migrated_;
      emit(PhysicsEventKind::BodyMigrated, id, home);
      wake_region_locked(home, RegionWakeReason::BodyMigratedIn);
    }
    record.migration_pending = false;
  }
  // Queued teleport commits apply at this boundary (WF-M5-005
  // design section 6), before migration so a teleported body's
  // home region settles in the same step.
  apply_teleport_commits();
  // Body migration again for teleport-committed bodies (the loop
  // above ran before commits applied).
  for (BodyId id : ids) {
    BodyRecord& record = bodies_.at(id);
    const world::ChunkCoord home = world::chunk_of(record.desc.position);
    if (record.migration_pending && home != record.home_region) {
      record.home_region = home;
      ++bodies_migrated_;
      emit(PhysicsEventKind::BodyMigrated, id, home);
      wake_region_locked(home, RegionWakeReason::BodyMigratedIn);
    }
    record.migration_pending = false;
  }
  // Y-rebase at the step boundary, after migration (design
  // s.5.4: migration-then-rebase pinned for event determinism).
  evaluate_y_rebase_locked();
  // Dynamics substeps (WF-M5-005): forces -> velocity solve over
  // the published contacts -> integrate -> position solve ->
  // broadphase+narrowphase publication -> sleep update. Broadphase
  // or narrowphase failure keeps the previous generation/contact
  // set live and stays observable; dynamics proceed on the last
  // published contacts (failure atomicity, design section 1).
  const auto step_started = std::chrono::steady_clock::now();
  const std::uint32_t substeps = compute_substeps();
  const double h = config_.step_seconds / substeps;
  if (dynamics_) {
    dynamics_->metrics = SolverMetrics{};
    dynamics_->metrics.step_index = step_index_ + 1;
    dynamics_->metrics.substeps_used = substeps;
  }
  for (std::uint32_t sub = 0; sub < substeps; ++sub) {
    run_dynamics_substep(h, sub + 1 == substeps);
  }
  // WEFT BODY character phase (WF-M5-006): sweeps run in the step
  // query phase, after this step's generation is published
  // (ADR-0012 section 7 rule 4), before snapshot publication so
  // the step snapshot carries post-move character transforms.
  {
    const auto character_started = std::chrono::steady_clock::now();
    run_character_phase();
    character_phase_ms_ = elapsed_ms(character_started);
  }
  // Quiescence evaluation at step end, after the sleep update
  // and character phase, before snapshot publication (design
  // s.5.4). Scheduling/observability only.
  evaluate_quiescence_locked();
  if (dynamics_) {
    dynamics_->metrics.step_total_ms = elapsed_ms(step_started);
    dynamics_->metrics.velocity_clamps = dynamics_->velocity_clamps;
    dynamics_->metrics.ccd_substep_clamps = dynamics_->ccd_substep_clamps;
    dynamics_->metrics.wakes = dynamics_->wakes;
    dynamics_->metrics.sleeps = dynamics_->sleeps;
    dynamics_->metrics.surface_fallbacks = dynamics_->surface_fallbacks;
    dynamics_->metrics.surface_invalid_samples = dynamics_->surface_invalid_samples;
    dynamics_->metrics.surface_stale_samples = dynamics_->surface_stale_samples;
    dynamics_->metrics.surface_revision_wakes = dynamics_->surface_revision_wakes;
    dynamics_->metrics.unload_support_wakes = dynamics_->unload_support_wakes;
    dynamics_->metrics.teleport_commits_applied = dynamics_->teleport_commits_applied;
    dynamics_->metrics.teleport_commits_dropped = dynamics_->teleport_commits_dropped;
    dynamics_->metrics.impulses_applied = dynamics_->impulses_applied;
    dynamics_->metrics.warm_start_hits = dynamics_->warm_start_hits;
    dynamics_->metrics.warm_start_misses = dynamics_->warm_start_misses;
  }
  ++step_index_;
  // WF-M5-008 P2: refresh save fingerprints so every mutation this
  // step performed (dynamics writeback, teleport commits, character
  // phase, sleep transitions, migration) bumps its home chunk's
  // physics_version. Unchanged sleeping bodies do not bump.
  for (auto& [id, record] : bodies_) {
    (void)id;
    refresh_body_save_fingerprint(record);
  }
  publish_snapshot();
  // WF-M5-009: step-boundary observatory intake (read-only;
  // allocation-free recording into the preallocated ring).
  record_observatory_step();
  publish_observatory_reports();
  // Step-size changes apply after the completed step: the step just
  // executed kept the old dt; the new dt governs from the next step
  // (ADR-0012 section 3 safe-switch flow).
  if (pending_step_.has_value()) {
    config_.step_seconds = pending_step_.value();
    pending_step_.reset();
    last_step_change_step_ = step_index_;
    ++step_changes_applied_;
    emit(PhysicsEventKind::StepSizeChanged, kInvalidBodyId, world::ChunkCoord{});
  }
}

// --- Dynamics (WF-M5-005) -------------------------------------------------

void PhysicsWorld::apply_teleport_commits() {
  if (teleport_queue_.empty()) return;
  std::vector<TeleportCommitRequest> queue = std::move(teleport_queue_);
  teleport_queue_.clear();
  for (const TeleportCommitRequest& request : queue) {
    auto it = bodies_.find(request.body);
    if (it == bodies_.end()) {
      // Body destroyed between queue and boundary: drop with zero
      // partial writes (design section 6).
      if (dynamics_) ++dynamics_->teleport_commits_dropped;
      continue;
    }
    BodyRecord& record = it->second;
    const Quat old_orientation = record.desc.orientation;
    drop_warm_cache_for(request.body);
    record.desc.position = request.position;
    record.desc.orientation = request.orientation.normalized();
    record.migration_pending = true;
    switch (request.velocity_policy) {
      case TeleportVelocityPolicy::Preserve:
        break;
      case TeleportVelocityPolicy::Reset:
        record.desc.linear_velocity = Vec3{};
        record.desc.angular_velocity = Vec3{};
        break;
      case TeleportVelocityPolicy::Set:
        record.desc.linear_velocity = request.set_velocity;
        record.desc.angular_velocity = request.set_angular_velocity;
        break;
      case TeleportVelocityPolicy::Transform: {
        const Quat delta = record.desc.orientation * Quat{-old_orientation.x,
                                                          -old_orientation.y,
                                                          -old_orientation.z,
                                                          old_orientation.w};
        record.desc.linear_velocity = delta.rotate(record.desc.linear_velocity);
        record.desc.angular_velocity = delta.rotate(record.desc.angular_velocity);
        break;
      }
    }
    invalidate_contacts_locked(request.body,
                               ContactInvalidationReason::TeleportCommitted);
    wake_record(record);
    // WF-M5-006: an attached character's controller state resets
    // deterministically with the commit (ground cleared, own
    // velocity per policy); the teleport transaction contract
    // itself is unchanged.
    character_on_teleport(request.body, request, old_orientation);
    if (dynamics_) ++dynamics_->teleport_commits_applied;
    PhysicsEvent event;
    event.kind = PhysicsEventKind::BodyTeleported;
    event.step_index = step_index_ + 1;
    event.body = request.body;
    event.region = world::chunk_of(request.position);
    event.teleport_policy = static_cast<int>(request.velocity_policy);
    events_.push_back(event);
  }
}

std::uint32_t PhysicsWorld::compute_substeps() const {
  std::uint32_t needed = 1;
  const double dt = config_.step_seconds;
  for (const auto& [id, record] : bodies_) {
    (void)id;
    if (record.desc.type != BodyType::Dynamic || record.desc.sleeping) continue;
    {
      auto region_it = regions_.find(world::chunk_of(record.desc.position));
      if (region_it == regions_.end() || !region_it->second.static_ready()) continue;
    }
    if (record.feature_size_m <= 0.0) continue;
    const double speed = std::sqrt(
        static_cast<double>(record.desc.linear_velocity.dot(record.desc.linear_velocity)));
    const double disp = speed * dt;
    const double allowed = 0.5 * record.feature_size_m;
    if (disp > allowed) {
      const auto k = static_cast<std::uint32_t>(std::ceil(disp / allowed));
      needed = std::max(needed, k);
    }
  }
  const std::uint32_t cap = solver_active_.max_ccd_substeps;
  if (needed > cap) {
    if (dynamics_) ++dynamics_->ccd_substep_clamps;
    return cap;
  }
  return needed;
}

void PhysicsWorld::run_dynamics_substep(double h, bool final_substep) {
  using namespace detail;
  // Build solver bodies in BodyId order (deterministic).
  std::vector<BodyId> ids;
  ids.reserve(bodies_.size());
  for (const auto& [id, record] : bodies_) {
    (void)record;
    ids.push_back(id);
  }
  std::sort(ids.begin(), ids.end());
  std::vector<SolverBody> bodies;
  bodies.reserve(ids.size());
  std::unordered_map<BodyId, int, BodyIdHash> index_map;
  for (BodyId id : ids) {
    const BodyRecord& record = bodies_.at(id);
    SolverBody body;
    body.id = id;
    body.type = record.desc.type;
    // WF-M5-007 Q2: a body participates in dynamics only when
    // its home region is collidable (statics real + restore
    // complete). A StaticPending region's bodies are dormant:
    // no integration, no contacts, no fall-through.
    {
      auto region_it = regions_.find(world::chunk_of(record.desc.position));
      body.active = region_it != regions_.end() && region_it->second.static_ready();
    }
    body.sleeping = record.desc.sleeping && record.desc.type == BodyType::Dynamic;
    body.unload_wake_relevant = record.unload_wake_relevant;
    body.mass = record.mass_kg;
    body.inv_mass = record.inv_mass;
    body.com_local = to_d(record.com_local);
    body.orientation = Quatd::from_f(record.desc.orientation).normalized();
    body.com = to_d(record.desc.position) + body.orientation.rotate(body.com_local);
    body.lin_vel = to_d(record.desc.linear_velocity);
    body.ang_vel = to_d(record.desc.angular_velocity);
    // WF-M5-006: attached characters are controller-moved; the
    // solver sees their actual velocity but never integrates or
    // rotates them (orientation is gameplay-owned).
    body.character = characters_.find(id) != characters_.end();
    if (body.character) body.ang_vel = Vec3d{};
    for (int i = 0; i < 3; ++i)
      for (int j = 0; j < 3; ++j)
        body.inv_inertia_local.m[i][j] =
            record.inv_inertia_local[static_cast<std::size_t>(i * 3 + j)];
    body.feature_size_m = record.feature_size_m;
    body.sleep_timer = record.desc.sleep_timer_seconds;
    index_map[id] = static_cast<int>(bodies.size());
    bodies.push_back(body);
  }
  auto index_of = [&](BodyId id) {
    auto it = index_map.find(id);
    return it == index_map.end() ? -1 : it->second;
  };

  SolverStepStats stats;
  SolverMetrics& metrics = dynamics_->metrics;

  const auto t0 = std::chrono::steady_clock::now();
  integrate_forces(bodies, config_.gravity_y, h, solver_active_, stats);
  // WF-M6-006 (S5-ROLL §7): a restored chunk's first substep
  // must solve over contacts published from the restored
  // poses, matching the uninterrupted run (whose first
  // substep solves over manifolds published at the previous
  // step's end from the capture poses). Without this, the
  // restored first substep sees an empty/stale manifold set
  // and only persistent points survive into constraints —
  // a materialization omission that flips degenerate
  // contact witnesses and diverges rolling trajectories.
  // Regeneration is deterministic from the restored poses,
  // so the republished set equals the reference publication.
  if (contacts_need_republish_) {
    contacts_need_republish_ = false;
    run_broadphase_stage();
    run_narrowphase_stage();
  }
  metrics.integration_ms += elapsed_ms(t0);

  // Surface resolution (design section 4): state provider -> material
  // provider -> body material fallback; illegal/stale samples are
  // rejected and counted, never reach the solver. The material
  // fallback depends only on the body, so it is converted once per
  // body per substep (the fallback counter still counts per call).
  std::vector<std::optional<SurfaceSide>> material_fallback_cache(bodies.size());
  auto resolve_surface = [&](int body_index, const Vec3d& point,
                             const Vec3d& normal) -> SurfaceSide {
    const SolverBody& body = bodies[static_cast<std::size_t>(body_index)];
    const BodyRecord& record = bodies_.at(body.id);
    const world::WorldPosition wp{point.x, point.y, point.z};
    const Vec3 nf = to_f(normal);
    auto convert = [](const SurfaceMaterial& sample) {
      SurfaceSide side;
      side.mu_static = sample.friction_static;
      side.mu_dynamic = sample.friction_dynamic;
      side.restitution = sample.restitution;
      side.depth_m = sample.surface_depth_m;
      side.compaction = sample.compaction;
      side.support_strength = sample.support_strength;
      side.deformation_response = sample.deformation_response;
      side.surface_velocity = to_d(sample.surface_velocity);
      side.has_surface_velocity = sample.has_surface_velocity;
      side.revision = sample.revision;
      side.from_provider = true;
      return side;
    };
    // Provider chain shared with the character controller
    // (resolve_surface_sample applies the same validation and
    // staleness counting).
    if (auto sample = resolve_surface_sample(body.id, wp, nf)) {
      return convert(sample.value());
    }
    ++dynamics_->surface_fallbacks;
    std::optional<SurfaceSide>& cached =
        material_fallback_cache[static_cast<std::size_t>(body_index)];
    if (!cached.has_value()) {
      cached = convert(surface_from_physics_material(record.desc.material));
    }
    return cached.value();
  };

  const auto t1 = std::chrono::steady_clock::now();
  // WF-M5-007 P2 support evaluation (design section 6.3): a
  // wake-relevant sleeping body is supported when its center of
  // mass projects inside the support polygon formed by its
  // remaining published contact points that can push against
  // gravity (normal within a 60-degree cone of up, separation
  // within 1 cm so speculative points do not count as rest
  // support). A single upward contact outside the COM projection
  // is not support: the body would tip, so it must wake.
  // Computed from the manifolds, not the built constraints, so
  // dormant sleeping-on-static contacts count. Zero gravity has
  // no support concept: every body counts as supported.
  {
    const auto manifolds = contact_manifolds();
    if (config_.gravity_y == 0.0) {
      for (SolverBody& body : bodies) body.has_support = true;
    } else {
      const double up_y = config_.gravity_y < 0.0 ? 1.0 : -1.0;
      constexpr double kSupportCos = 0.5;        // 60-degree cone
      constexpr double kSupportSeparationM = 0.01;
      std::vector<std::vector<std::pair<double, double>>> support_points(bodies.size());
      for (const ContactManifold& manifold : *manifolds) {
        const int ia = index_of(manifold.pair.a);
        const int ib = index_of(manifold.pair.b);
        if (ia < 0 || ib < 0) continue;
        for (const ContactPoint& point : manifold.points) {
          if (point.separation > kSupportSeparationM) continue;
          const double ny = static_cast<double>(point.normal.y) * up_y;
          if (ny > kSupportCos) {
            support_points[static_cast<std::size_t>(ib)].emplace_back(point.position.x,
                                                                      point.position.z);
          }
          if (ny < -kSupportCos) {
            support_points[static_cast<std::size_t>(ia)].emplace_back(point.position.x,
                                                                      point.position.z);
          }
        }
      }
      // Point-in-support-polygon: convex hull (monotone chain)
      // of the supporting points; degenerate hulls (point /
      // segment) support only a COM within 2 cm. Hulls are tiny
      // (manifold points per body), so this stays cheap and is
      // only evaluated for wake-relevant bodies.
      auto com_supported = [](const SolverBody& body,
                              std::vector<std::pair<double, double>> points) {
        if (points.empty()) return false;
        std::sort(points.begin(), points.end());
        points.erase(std::unique(points.begin(), points.end()), points.end());
        const double px = body.com.x, pz = body.com.z;
        constexpr double kDegenerateTolM = 0.02;
        if (points.size() == 1) {
          const double dx = px - points[0].first, dz = pz - points[0].second;
          return dx * dx + dz * dz <= kDegenerateTolM * kDegenerateTolM;
        }
        auto cross = [](const std::pair<double, double>& o,
                        const std::pair<double, double>& a,
                        const std::pair<double, double>& b) {
          return (a.first - o.first) * (b.second - o.second) -
                 (a.second - o.second) * (b.first - o.first);
        };
        std::vector<std::pair<double, double>> hull;
        for (const auto& p : points) {
          while (hull.size() >= 2 &&
                 cross(hull[hull.size() - 2], hull[hull.size() - 1], p) <= 0.0) {
            hull.pop_back();
          }
          hull.push_back(p);
        }
        const std::size_t lower_size = hull.size();
        for (std::size_t i = points.size() - 1; i-- > 0;) {
          const auto& p = points[i];
          while (hull.size() > lower_size &&
                 cross(hull[hull.size() - 2], hull[hull.size() - 1], p) <= 0.0) {
            hull.pop_back();
          }
          hull.push_back(p);
        }
        hull.pop_back();  // last point repeats the first
        if (hull.size() < 3) {
          // Segment support: distance from COM to the segment.
          const auto& a = hull.front();
          const auto& b = hull.back();
          const double abx = b.first - a.first, abz = b.second - a.second;
          const double len2 = abx * abx + abz * abz;
          double t = len2 > 0.0 ? ((px - a.first) * abx + (pz - a.second) * abz) / len2 : 0.0;
          t = std::clamp(t, 0.0, 1.0);
          const double dx = px - (a.first + t * abx), dz = pz - (a.second + t * abz);
          return dx * dx + dz * dz <= kDegenerateTolM * kDegenerateTolM;
        }
        // CCW hull: COM must stay left of every edge (small
        // negative tolerance for points resting exactly on an
        // edge line).
        for (std::size_t i = 0; i < hull.size(); ++i) {
          const auto& a = hull[i];
          const auto& b = hull[(i + 1) % hull.size()];
          if (cross(a, b, {px, pz}) < -1e-9) return false;
        }
        return true;
      };
      for (std::size_t i = 0; i < bodies.size(); ++i) {
        if (!bodies[i].unload_wake_relevant) continue;
        bodies[i].has_support = com_supported(bodies[i], support_points[i]);
      }
    }
  }
  std::vector<std::pair<int, int>> dormant_edges;
  std::vector<std::uint64_t> dormant_keys;
  std::vector<ContactConstraint> constraints = build_constraints(
      bodies, *contact_manifolds(), index_of, resolve_surface, solver_active_,
      dynamics_->warm_cache, dynamics_->persistent_points, h,
      std::abs(config_.gravity_y), stats, dormant_edges, dormant_keys);
  metrics.manifold_build_ms += elapsed_ms(t1);
  metrics.constraints = constraints.size();
  metrics.points_solved = constraints.size();
  metrics.dormant_points_skipped += stats.dormant_points_skipped;
  metrics.duplicate_points_skipped += stats.duplicate_points_skipped;
  dynamics_->warm_start_hits += stats.warm_hits;
  dynamics_->warm_start_misses += stats.warm_misses;

  std::vector<std::vector<int>> islands;
  std::vector<int> island_of =
      compute_islands(bodies, constraints, dormant_edges, islands);
  wake_pass(bodies, constraints, island_of, solver_active_, stats);
  // Consume unload wake relevance for every body this substep
  // evaluated while active (woken or confirmed supported). An
  // inactive body (home region not collidable) keeps its
  // relevance until it next participates.
  for (const SolverBody& body : bodies) {
    if (body.unload_wake_relevant && body.active) {
      bodies_.at(body.id).unload_wake_relevant = false;
    }
  }
  refresh_effective_masses(bodies, constraints);
  metrics.constraints = constraints.size();

  const auto t2 = std::chrono::steady_clock::now();
  stats.velocity_iterations_used =
      solve_velocity(bodies, constraints, island_of, solver_active_);
  clamp_speeds(bodies, solver_active_, stats);
  metrics.solver_velocity_ms += elapsed_ms(t2);

  // Compaction feedback: report solved normal impulses to the
  // surface state provider (design 4.3).
  if (surface_state_provider_) {
    for (const ContactConstraint& c : constraints) {
      if (c.acc_n <= 0.0) continue;
      const world::WorldPosition wp{c.point.x, c.point.y, c.point.z};
      surface_state_provider_->report_contact_load(
          bodies[static_cast<std::size_t>(c.a)].id, wp, c.acc_n, h);
      surface_state_provider_->report_contact_load(
          bodies[static_cast<std::size_t>(c.b)].id, wp, c.acc_n, h);
    }
  }
  rebuild_warm_cache(constraints, dynamics_->warm_cache, dormant_keys);

  const auto t3 = std::chrono::steady_clock::now();
  integrate_positions(bodies, h);
  metrics.integration_ms += elapsed_ms(t3);

  const auto t4 = std::chrono::steady_clock::now();
  stats.position_iterations_used =
      solve_position(bodies, constraints, solver_active_, h, std::abs(config_.gravity_y));
  metrics.solver_position_ms += elapsed_ms(t4);

  // Sleep update (islands from this substep's contacts).
  update_sleep(bodies, islands, solver_active_, h, stats);

  // Write back into records + sleep/wake events + island info.
  std::size_t awake = 0, sleeping = 0;
  for (std::size_t i = 0; i < bodies.size(); ++i) {
    SolverBody& body = bodies[i];
    BodyRecord& record = bodies_.at(body.id);
    // WF-M5-006: attached characters keep the controller-written
    // transform; solver write-back must not perturb it.
    if (body.type != BodyType::Static && !body.character) {
      const Vec3d origin = body.origin();
      record.desc.position = world::WorldPosition{origin.x, origin.y, origin.z};
      record.desc.orientation = body.orientation.normalized().to_f();
      // WF-M5-007 P2: natural border crossings re-home at the
      // next step boundary. Integration is world-level, so the
      // crossing step itself is unaffected; the migration pass
      // settles home_region and emits BodyMigrated exactly once.
      if (world::chunk_of(record.desc.position) != record.home_region) {
        record.migration_pending = true;
      }
    }
    if (body.is_dynamic()) {
      record.desc.linear_velocity = to_f(body.lin_vel);
      record.desc.angular_velocity = to_f(body.ang_vel);
      record.desc.sleeping = body.sleeping;
      record.desc.sleep_timer_seconds = body.sleep_timer;
      if (body.sleeping) ++sleeping; else ++awake;
    }
    record.island_index = island_of[i];
    record.island_members =
        island_of[i] >= 0 ? islands[static_cast<std::size_t>(island_of[i])].size() : 0;
    record.island_sleeping = body.sleeping;
    if (body.woke_this_step) {
      events_.push_back(PhysicsEvent{PhysicsEventKind::BodyWoke, step_index_ + 1,
                                     body.id, record.home_region});
    }
    if (body.slept_this_step) {
      events_.push_back(PhysicsEvent{PhysicsEventKind::BodySlept, step_index_ + 1,
                                     body.id, record.home_region});
    }
  }
  metrics.islands = islands.size();
  metrics.velocity_iterations_used =
      std::max(metrics.velocity_iterations_used, stats.velocity_iterations_used);
  metrics.position_iterations_used =
      std::max(metrics.position_iterations_used, stats.position_iterations_used);
  // Island aggregates from the island list this substep already
  // computed (WF-M5-009): no extra traversal of bodies.
  metrics.largest_island = 0;
  metrics.sleeping_islands = 0;
  for (std::size_t& bucket : metrics.island_histogram) bucket = 0;
  for (const std::vector<int>& island : islands) {
    const std::size_t size = island.size();
    metrics.largest_island = std::max(metrics.largest_island, size);
    const std::size_t bucket = size <= 1 ? 0 : size <= 4 ? 1 : size <= 16 ? 2 : size <= 64 ? 3 : 4;
    ++metrics.island_histogram[bucket];
    bool all_sleeping = !island.empty();
    for (int member : island) {
      if (!bodies[static_cast<std::size_t>(member)].sleeping) all_sleeping = false;
    }
    if (all_sleeping) ++metrics.sleeping_islands;
  }
  metrics.bodies_awake = awake;
  metrics.bodies_sleeping = sleeping;
  dynamics_->velocity_clamps += stats.velocity_clamps;
  dynamics_->wakes += stats.wakes;
  dynamics_->sleeps += stats.sleeps;
  dynamics_->surface_revision_wakes += stats.surface_revision_wakes;
  dynamics_->unload_support_wakes += stats.unload_support_wakes;

  // Collide at the new poses: broadphase + narrowphase publish.
  const auto t5 = std::chrono::steady_clock::now();
  run_broadphase_stage();
  metrics.broadphase_ms += elapsed_ms(t5);
  const auto t6 = std::chrono::steady_clock::now();
  run_narrowphase_stage();
  metrics.narrowphase_ms += elapsed_ms(t6);
  (void)final_substep;
}

// --- Dynamics public API (WF-M5-005) --------------------------------------

Status PhysicsWorld::set_body_velocity(BodyId id, const Vec3& linear,
                                       const Vec3& angular) {
  if (Status status = require_running(); !status) return status;
  if (!std::isfinite(linear.x) || !std::isfinite(linear.y) || !std::isfinite(linear.z) ||
      !std::isfinite(angular.x) || !std::isfinite(angular.y) ||
      !std::isfinite(angular.z)) {
    return make_error(ErrorCode::InvalidArgument, "body velocities must be finite");
  }
  auto it = bodies_.find(id);
  if (it == bodies_.end()) {
    return make_error(ErrorCode::NotFound, "body id is not registered");
  }
  if (it->second.desc.type == BodyType::Static) {
    return make_error(ErrorCode::InvalidArgument,
                      "static bodies have infinite mass and no velocity");
  }
  it->second.desc.linear_velocity = linear;
  it->second.desc.angular_velocity = angular;
  wake_record(it->second);
  wake_region_locked(world::chunk_of(it->second.desc.position),
                     RegionWakeReason::ImpulseOrVelocity);
  refresh_body_save_fingerprint(it->second);  // WF-M5-008 P2
  return ok_status();
}

Status PhysicsWorld::apply_impulse(BodyId id, const Vec3& impulse_ns,
                                   const world::WorldPosition& world_point) {
  if (Status status = require_running(); !status) return status;
  if (!std::isfinite(impulse_ns.x) || !std::isfinite(impulse_ns.y) ||
      !std::isfinite(impulse_ns.z) || !std::isfinite(world_point.x) ||
      !std::isfinite(world_point.y) || !std::isfinite(world_point.z)) {
    return make_error(ErrorCode::InvalidArgument, "impulse and point must be finite");
  }
  auto it = bodies_.find(id);
  if (it == bodies_.end()) {
    return make_error(ErrorCode::NotFound, "body id is not registered");
  }
  BodyRecord& record = it->second;
  if (record.desc.type != BodyType::Dynamic) {
    return make_error(ErrorCode::InvalidArgument,
                      "impulses apply to Dynamic bodies only (Static/Kinematic are "
                      "infinite-mass)");
  }
  wake_record(record);
  using namespace detail;
  const Quatd orientation = Quatd::from_f(record.desc.orientation).normalized();
  const Vec3d com = to_d(record.desc.position) + orientation.rotate(to_d(record.com_local));
  const Vec3d r = to_d(world_point) - com;
  const Vec3d impulse = to_d(impulse_ns);
  Vec3d lin = to_d(record.desc.linear_velocity) + impulse * record.inv_mass;
  Mat3d inv_local;
  for (int i = 0; i < 3; ++i)
    for (int j = 0; j < 3; ++j)
      inv_local.m[i][j] = record.inv_inertia_local[static_cast<std::size_t>(i * 3 + j)];
  const Mat3d rot = Mat3d::from_quat(orientation);
  const Mat3d inv_world = rot.mul(inv_local).mul(rot.transposed());
  Vec3d ang = to_d(record.desc.angular_velocity) + inv_world.mul(r.cross(impulse));
  record.desc.linear_velocity = to_f(lin);
  record.desc.angular_velocity = to_f(ang);
  if (dynamics_) ++dynamics_->impulses_applied;
  wake_region_locked(world::chunk_of(record.desc.position),
                     RegionWakeReason::ImpulseOrVelocity);
  refresh_body_save_fingerprint(record);  // WF-M5-008 P2
  return ok_status();
}

Status PhysicsWorld::apply_angular_impulse(BodyId id, const Vec3& angular_impulse) {
  if (Status status = require_running(); !status) return status;
  if (!std::isfinite(angular_impulse.x) || !std::isfinite(angular_impulse.y) ||
      !std::isfinite(angular_impulse.z)) {
    return make_error(ErrorCode::InvalidArgument, "angular impulse must be finite");
  }
  auto it = bodies_.find(id);
  if (it == bodies_.end()) {
    return make_error(ErrorCode::NotFound, "body id is not registered");
  }
  BodyRecord& record = it->second;
  if (record.desc.type != BodyType::Dynamic) {
    return make_error(ErrorCode::InvalidArgument,
                      "impulses apply to Dynamic bodies only");
  }
  wake_record(record);
  using namespace detail;
  const Quatd orientation = Quatd::from_f(record.desc.orientation).normalized();
  Mat3d inv_local;
  for (int i = 0; i < 3; ++i)
    for (int j = 0; j < 3; ++j)
      inv_local.m[i][j] = record.inv_inertia_local[static_cast<std::size_t>(i * 3 + j)];
  const Mat3d rot = Mat3d::from_quat(orientation);
  const Mat3d inv_world = rot.mul(inv_local).mul(rot.transposed());
  const Vec3d ang =
      to_d(record.desc.angular_velocity) + inv_world.mul(to_d(angular_impulse));
  record.desc.angular_velocity = to_f(ang);
  if (dynamics_) ++dynamics_->impulses_applied;
  wake_region_locked(world::chunk_of(record.desc.position),
                     RegionWakeReason::ImpulseOrVelocity);
  refresh_body_save_fingerprint(record);  // WF-M5-008 P2
  return ok_status();
}

Status PhysicsWorld::wake_body(BodyId id) {
  if (Status status = require_running(); !status) return status;
  auto it = bodies_.find(id);
  if (it == bodies_.end()) {
    return make_error(ErrorCode::NotFound, "body id is not registered");
  }
  wake_record(it->second);
  wake_region_locked(world::chunk_of(it->second.desc.position),
                     RegionWakeReason::ImpulseOrVelocity);
  refresh_body_save_fingerprint(it->second);  // WF-M5-008 P2
  return ok_status();
}

Result<std::optional<IslandInfo>> PhysicsWorld::body_island(BodyId id) const {
  auto it = bodies_.find(id);
  if (it == bodies_.end()) {
    return make_error(ErrorCode::NotFound, "body id is not registered");
  }
  if (it->second.island_index < 0) return std::optional<IslandInfo>{};
  IslandInfo info;
  info.island_index = static_cast<std::uint32_t>(it->second.island_index);
  info.member_count = it->second.island_members;
  info.sleeping = it->second.island_sleeping;
  return std::optional<IslandInfo>{info};
}

SolverMetrics PhysicsWorld::solver_metrics() const {
  return dynamics_ ? dynamics_->metrics : SolverMetrics{};
}

std::optional<SurfaceMaterial> PhysicsWorld::resolve_surface_sample(
    BodyId body, const world::WorldPosition& point, const Vec3& normal) {
  auto try_sample = [&](const std::optional<SurfaceMaterial>& sample)
      -> std::optional<SurfaceMaterial> {
    if (!sample.has_value()) return std::nullopt;
    if (!validate_surface_material(sample.value())) {
      if (dynamics_) ++dynamics_->surface_invalid_samples;
      return std::nullopt;
    }
    if (sample->valid_until_step < step_index_ + 1) {
      if (dynamics_) ++dynamics_->surface_stale_samples;
      return std::nullopt;
    }
    return sample;
  };
  if (surface_state_provider_) {
    if (auto sample = try_sample(surface_state_provider_->state_at(body, point, normal))) {
      return sample;
    }
  }
  if (surface_material_provider_) {
    if (auto sample =
            try_sample(surface_material_provider_->material_at(body, point, normal))) {
      return sample;
    }
  }
  return std::nullopt;
}

SurfaceMaterial PhysicsWorld::surface_sample_at(BodyId body,
                                                const world::WorldPosition& point,
                                                const Vec3& normal) {
  if (auto sample = resolve_surface_sample(body, point, normal)) {
    return sample.value();
  }
  if (dynamics_) ++dynamics_->surface_fallbacks;
  auto it = bodies_.find(body);
  if (it == bodies_.end()) return SurfaceMaterial{};
  return surface_from_physics_material(it->second.desc.material);
}

Status PhysicsWorld::queue_teleport_commit(const TeleportCommitRequest& request) {
  if (Status status = require_running(); !status) return status;
  if (bodies_.find(request.body) == bodies_.end()) {
    return make_error(ErrorCode::NotFound, "teleport body id is not registered");
  }
  if (!std::isfinite(request.position.x) || !std::isfinite(request.position.y) ||
      !std::isfinite(request.position.z)) {
    return make_error(ErrorCode::InvalidArgument, "teleport position must be finite");
  }
  if (!std::isfinite(request.orientation.x) || !std::isfinite(request.orientation.y) ||
      !std::isfinite(request.orientation.z) || !std::isfinite(request.orientation.w)) {
    return make_error(ErrorCode::InvalidArgument, "teleport orientation must be finite");
  }
  if (request.velocity_policy == TeleportVelocityPolicy::Set &&
      (!std::isfinite(request.set_velocity.x) ||
       !std::isfinite(request.set_velocity.y) ||
       !std::isfinite(request.set_velocity.z) ||
       !std::isfinite(request.set_angular_velocity.x) ||
       !std::isfinite(request.set_angular_velocity.y) ||
       !std::isfinite(request.set_angular_velocity.z))) {
    return make_error(ErrorCode::InvalidArgument, "teleport set velocities must be finite");
  }
  teleport_queue_.push_back(request);
  wake_region_locked(world::chunk_of(request.position),
                     RegionWakeReason::TeleportCommit);
  return ok_status();
}

void PhysicsWorld::process_shape_boundary() {
  shapes_.step_boundary();
  for (const ShapeEvent& shape_event : shapes_.drain_events()) {
    PhysicsEvent event;
    event.step_index = step_index_;
    event.shape = shape_event.handle;
    switch (shape_event.kind) {
      case ShapeEvent::Kind::Ready:
        event.kind = PhysicsEventKind::ShapeCookReady;
        break;
      case ShapeEvent::Kind::Failed:
        event.kind = PhysicsEventKind::ShapeCookFailed;
        break;
      case ShapeEvent::Kind::Cancelled:
        event.kind = PhysicsEventKind::ShapeCookCancelled;
        break;
    }
    events_.push_back(event);
  }
  // Region static readiness (WF-M5-007 P1): a pending region
  // becomes collidable only when its statics are real — assigned
  // shapes Ready, derived terrain body registered, and no
  // captured-state restore outstanding. A failed/cancelled shape
  // keeps the region pending and is reported once per assignment
  // (observable, never silently empty space).
  for (auto& [coord, region] : regions_) {
    if (region.static_ready()) continue;
    auto rt = region_runtime_.find(coord);
    if (rt != region_runtime_.end() && rt->second.terrain_pending) {
      if (Status status = register_terrain_body_locked(coord); !status) {
        if (status.error().code != ErrorCode::Unavailable) {
          ++region_static_failures_;
          rt->second.last_failure = status.error();
          if (!region_static_failed_reported_[coord]) {
            region_static_failed_reported_[coord] = true;
            emit(PhysicsEventKind::RegionStaticFailed, kInvalidBodyId, coord);
          }
        }
        continue;
      }
    }
    auto assigned = region_static_shapes_.find(coord);
    if (assigned != region_static_shapes_.end() && !assigned->second.empty()) {
      bool any_failed = false;
      for (ShapeHandle handle : assigned->second) {
        auto state = shapes_.shape_state(handle);
        if (!state || state.value() == ShapeState::Failed ||
            state.value() == ShapeState::Cancelled) {
          any_failed = true;
        }
      }
      if (any_failed) {
        if (!region_static_failed_reported_[coord]) {
          region_static_failed_reported_[coord] = true;
          ++region_static_failures_;
          emit(PhysicsEventKind::RegionStaticFailed, kInvalidBodyId, coord);
        }
        continue;
      }
    }
    maybe_activate_region_locked(coord);
  }
}

void PhysicsWorld::publish_snapshot() {
  auto snapshot = std::make_shared<TransformSnapshot>();
  snapshot->step_index = step_index_;
  snapshot->interpolation_alpha = interpolation_alpha_;
  {
    std::lock_guard<std::mutex> lock(snapshot_mutex_);
    if (snapshot_) snapshot->previous = snapshot_->current;
  }
  std::vector<BodyId> ids;
  ids.reserve(bodies_.size());
  for (const auto& [id, record] : bodies_) {
    (void)record;
    ids.push_back(id);
  }
  std::sort(ids.begin(), ids.end());
  for (BodyId id : ids) {
    const BodyRecord& record = bodies_.at(id);
    if (regions_.find(world::chunk_of(record.desc.position)) == regions_.end()) {
      continue;  // dormant: home region inactive
    }
    snapshot->current.push_back(
        BodyTransform{id, record.desc.position, record.desc.orientation});
  }
  std::lock_guard<std::mutex> lock(snapshot_mutex_);
  snapshot_ = std::move(snapshot);
}

std::shared_ptr<const TransformSnapshot> PhysicsWorld::snapshot() const {
  std::lock_guard<std::mutex> lock(snapshot_mutex_);
  return snapshot_;
}

void PhysicsWorld::set_interpolation_alpha(double alpha) {
  if (!std::isfinite(alpha) || alpha < 0.0) {
    interpolation_alpha_ = 0.0;
  } else if (alpha >= 1.0) {
    interpolation_alpha_ = 0.999999;
  } else {
    interpolation_alpha_ = alpha;
  }
}

// --- Broadphase & spatial queries (WF-M5-003) ---------------------------------

namespace {

// Regions overlapped by a double world AABB (X/Z footprint),
// ascending, always containing `home`.
std::vector<world::ChunkCoord> regions_for_aabb(const BroadphaseAabb& aabb,
                                                world::ChunkCoord home) {
  const world::ChunkCoord lo = world::chunk_of(aabb.min);
  const world::ChunkCoord hi = world::chunk_of(aabb.max);
  std::vector<world::ChunkCoord> regions;
  for (std::int32_t cx = lo.cx; cx <= hi.cx; ++cx) {
    for (std::int32_t cz = lo.cz; cz <= hi.cz; ++cz) {
      regions.push_back(world::ChunkCoord{cx, cz});
    }
  }
  if (std::find(regions.begin(), regions.end(), home) == regions.end()) {
    regions.push_back(home);
    std::sort(regions.begin(), regions.end());
  }
  return regions;
}

}  // namespace

BroadphaseInputSnapshot PhysicsWorld::build_broadphase_snapshot() const {
  BroadphaseInputSnapshot snapshot;
  snapshot.step_index = step_index_ + 1;
  std::vector<BodyId> ids;
  ids.reserve(bodies_.size());
  for (const auto& [id, record] : bodies_) {
    (void)record;
    ids.push_back(id);
  }
  std::sort(ids.begin(), ids.end());
  snapshot.bodies.reserve(ids.size());
  for (BodyId id : ids) {
    const BodyRecord& record = bodies_.at(id);
    const BodyDesc& desc = record.desc;
    BroadphaseBodyInput input;
    input.id = id;
    input.shape = desc.shape;
    input.type = desc.type;
    input.home_region = world::chunk_of(desc.position);
    input.filter = desc.filter;
    input.sleeping = desc.sleeping;
    input.character = desc.character;
    auto region_it = regions_.find(input.home_region);
    input.region_active =
        region_it != regions_.end() && region_it->second.static_ready();

    // Default: declared bounds, not shape-ready. A Ready shape
    // replaces these with exact cooked bounds.
    BroadphaseAabb declared;
    declared.min = world::WorldPosition{desc.position.x - desc.collider_half_extents.x,
                                        desc.position.y - desc.collider_half_extents.y,
                                        desc.position.z - desc.collider_half_extents.z};
    declared.max = world::WorldPosition{desc.position.x + desc.collider_half_extents.x,
                                        desc.position.y + desc.collider_half_extents.y,
                                        desc.position.z + desc.collider_half_extents.z};
    input.aabb = declared;
    input.registered_regions = regions_for_aabb(declared, input.home_region);
    input.shape_ready = false;

    if (desc.shape.valid() && desc.shape.version == shapes_.cook_version()) {
      if (auto cooked = shapes_.cooked_shape(desc.shape); cooked) {
        const CookedShape& shape = *cooked.value();
        input.shape_ready = true;
        if (shape.kind == ShapeKind::Plane) {
          input.unbounded_plane = true;
          const Mat4 m = desc.orientation.normalized().to_mat4();
          const Vec3 ln = shape.plane_normal;
          Vec3 world_n{m.m[0] * ln.x + m.m[4] * ln.y + m.m[8] * ln.z,
                       m.m[1] * ln.x + m.m[5] * ln.y + m.m[9] * ln.z,
                       m.m[2] * ln.x + m.m[6] * ln.y + m.m[10] * ln.z};
          world_n = world_n.normalized();
          input.plane_normal = world_n;
          input.plane_offset = static_cast<double>(shape.plane_offset) +
                               static_cast<double>(world_n.x) * desc.position.x +
                               static_cast<double>(world_n.y) * desc.position.y +
                               static_cast<double>(world_n.z) * desc.position.z;
          input.registered_regions = {input.home_region};
        } else if (auto bounds = shape_world_bounds(shape, Vec3{0.0f, 0.0f, 0.0f},
                                                    desc.orientation);
                   bounds && bounds.value().finite) {
          BroadphaseAabb world_aabb;
          world_aabb.min = world::WorldPosition{
              desc.position.x + static_cast<double>(bounds.value().min.x),
              desc.position.y + static_cast<double>(bounds.value().min.y),
              desc.position.z + static_cast<double>(bounds.value().min.z)};
          world_aabb.max = world::WorldPosition{
              desc.position.x + static_cast<double>(bounds.value().max.x),
              desc.position.y + static_cast<double>(bounds.value().max.y),
              desc.position.z + static_cast<double>(bounds.value().max.z)};
          // Containment expansion: float-rounded local bounds must
          // never under-cover after double translation.
          const double extent = std::max({world_aabb.max.x - world_aabb.min.x,
                                          world_aabb.max.y - world_aabb.min.y,
                                          world_aabb.max.z - world_aabb.min.z});
          input.aabb = world_aabb.expanded(1e-6 + 1e-6 * extent);
          input.registered_regions = regions_for_aabb(input.aabb, input.home_region);
        }
      }
    }

    // Velocity-aware dynamic fat margin (design doc s.6): base +
    // speed * step * scale, capped by the config max when set.
    if (desc.type == BodyType::Static) {
      input.fatten_margin_m = 0.0;
    } else {
      const double speed = std::sqrt(static_cast<double>(desc.linear_velocity.x) *
                                         desc.linear_velocity.x +
                                     static_cast<double>(desc.linear_velocity.y) *
                                         desc.linear_velocity.y +
                                     static_cast<double>(desc.linear_velocity.z) *
                                         desc.linear_velocity.z);
      double margin = broadphase_config_.fatten_margin_m +
                      speed * config_.step_seconds *
                          broadphase_config_.dynamic_fatten_velocity_scale;
      if (broadphase_config_.dynamic_fatten_max_margin_m > 0.0) {
        margin = std::min(margin, broadphase_config_.dynamic_fatten_max_margin_m);
      }
      input.fatten_margin_m = margin;
    }
    snapshot.bodies.push_back(std::move(input));
  }
  return snapshot;
}

void PhysicsWorld::run_broadphase_stage() {
  bool config_changed = false;
  if (broadphase_config_pending_.has_value()) {
    broadphase_config_ = broadphase_config_pending_.value();
    broadphase_config_pending_.reset();
    config_changed = true;
  }
  if (broadphase_filter_pending_.has_value()) {
    broadphase_filter_ = broadphase_filter_pending_.value();
    broadphase_filter_pending_.reset();
    config_changed = true;
  }
  if (config_changed) {
    contacts_config_dirty_ = true;  // filter semantics changed: unfreeze all
    events_.push_back(PhysicsEvent{PhysicsEventKind::BroadphaseConfigChanged,
                                   step_index_ + 1, kInvalidBodyId,
                                   world::ChunkCoord{}});
  }
  BroadphaseInputSnapshot snapshot = build_broadphase_snapshot();
  auto result = broadphase_.build_generation(snapshot, broadphase_config_, broadphase_filter_);
  if (result) {
    broadphase_status_ = ok_status();
    // Narrowphase (WF-M5-004) filters against the same snapshot
    // the published generation was built from.
    last_broadphase_snapshot_ = std::move(snapshot);
    // Generation coverage is claimed only for collidable
    // regions: a StaticPending region's bodies were excluded
    // from this generation's candidacy.
    generation_regions_.clear();
    for (const auto& [coord, region] : regions_) {
      if (region.static_ready()) generation_regions_.push_back(coord);
    }
    return;
  }
  broadphase_status_ = result.error();
  if (result.error().code == ErrorCode::CapacityExceeded) {
    const BroadphaseCapacityReport report = broadphase_.last_capacity_report();
    const world::ChunkCoord region =
        report.regions.empty() ? world::ChunkCoord{} : report.regions.front();
    events_.push_back(PhysicsEvent{PhysicsEventKind::BroadphaseCapacityExceeded,
                                   step_index_ + 1, kInvalidBodyId, region});
  } else {
    events_.push_back(PhysicsEvent{PhysicsEventKind::BroadphaseGenerationFailed,
                                   step_index_ + 1, kInvalidBodyId,
                                   world::ChunkCoord{}});
  }
}

std::vector<BroadphasePair> PhysicsWorld::broadphase_pairs() const {
  return broadphase_.published_pairs();
}

BroadphaseMetrics PhysicsWorld::broadphase_metrics() const { return broadphase_.metrics(); }

BroadphaseGenerationInfo PhysicsWorld::broadphase_generation() const {
  return broadphase_.generation_info();
}

BroadphaseCapacityReport PhysicsWorld::last_broadphase_capacity_report() const {
  return broadphase_.last_capacity_report();
}

Status PhysicsWorld::set_broadphase_config(const BroadphaseConfig& config) {
  if (Status status = require_running(); !status) return status;
  if (Status status = validate_broadphase_config(config); !status) return status;
  broadphase_config_pending_ = config;
  return ok_status();
}

Status PhysicsWorld::set_broadphase_filter_context(const BroadphaseFilterContext& context) {
  if (Status status = require_running(); !status) return status;
  if (Status status = validate_broadphase_filter(context); !status) return status;
  broadphase_filter_pending_ =
      make_broadphase_filter_context(context.class_mask, context.forbidden_pairs);
  return ok_status();
}

// --- Narrowphase stage & contact cache (WF-M5-004) -------------------------

void PhysicsWorld::run_narrowphase_stage() {
  bool config_changed = contacts_config_dirty_;
  if (narrowphase_config_pending_.has_value()) {
    narrowphase_config_ = narrowphase_config_pending_.value();
    narrowphase_config_pending_.reset();
    config_changed = true;
    events_.push_back(PhysicsEvent{PhysicsEventKind::NarrowphaseConfigChanged,
                                   step_index_ + 1, kInvalidBodyId,
                                   world::ChunkCoord{}});
  }
  contacts_config_dirty_ = false;
  const auto started = std::chrono::steady_clock::now();
  const BroadphaseGenerationInfo generation = broadphase_.generation_info();
  if (!broadphase_status_) {
    // The broadphase kept its previous generation; narrowphase
    // keeps its previous contact set with it (design s.9).
    narrowphase_status_ = broadphase_status_;
    narrowphase_metrics_ = NarrowphaseMetrics{};
    narrowphase_metrics_.generation_id = generation.generation;
    narrowphase_metrics_.generation_failures = 1;
    events_.push_back(PhysicsEvent{PhysicsEventKind::NarrowphaseGenerationFailed,
                                   step_index_ + 1, kInvalidBodyId,
                                   world::ChunkCoord{}});
    return;
  }
  NarrowphaseRunInput input;
  input.pairs = broadphase_.published_pairs();
  input.generation_id = generation.generation;
  input.expected_generation_id = generation.generation;
  input.filter = broadphase_filter_;
  // Cooked geometry is borrowed by the engine for the duration of
  // generate(); keep the shared_ptrs alive in this scope.
  std::vector<std::shared_ptr<const CookedShape>> cooked_keepalive;
  cooked_keepalive.reserve(last_broadphase_snapshot_.bodies.size());
  input.bodies.reserve(last_broadphase_snapshot_.bodies.size());
  for (const BroadphaseBodyInput& body : last_broadphase_snapshot_.bodies) {
    NarrowphaseBodyInput converted;
    converted.broadphase = body;
    converted.shape_revision = body.shape.version;
    auto record_it = bodies_.find(body.id);
    if (record_it != bodies_.end()) {
      converted.registered = true;
      converted.position = record_it->second.desc.position;
      converted.orientation = record_it->second.desc.orientation;
      if (body.shape.valid()) {
        if (auto cooked = shapes_.cooked_shape(body.shape)) {
          converted.cooked = cooked.value().get();
          cooked_keepalive.push_back(cooked.value());
        }
      }
    }
    input.bodies.push_back(converted);
  }
  std::sort(input.bodies.begin(), input.bodies.end(),
            [](const NarrowphaseBodyInput& a, const NarrowphaseBodyInput& b) {
              return a.broadphase.id < b.broadphase.id;
            });
  // Narrowphase geometry runs in pair-relative frames (pair
  // midpoint, double): float precision holds at any world offset
  // or altitude without region-frame anchoring (WF-M5-007 P3,
  // TD-M5-007-01).
  // Frozen-pair manifold reuse (WF-M5-005 design 8.3): a pair whose
  // bodies' poses and shape revisions are bitwise unchanged since
  // the last successful collide regenerates the identical manifold;
  // reuse it instead of recomputing. Any config/filter change,
  // wake, teleport, or transform change unfreezes the pair.
  std::vector<ContactManifold> reused;
  std::size_t frozen_pairs = 0;
  if (!config_changed) {
    std::vector<BroadphasePair> active_pairs;
    active_pairs.reserve(input.pairs.size());
    std::shared_ptr<const std::vector<ContactManifold>> previous;
    {
      std::lock_guard<std::mutex> lock(contacts_mutex_);
      previous = contacts_;
    }
    auto body_frozen = [&](BodyId id) {
      auto it = bodies_.find(id);
      if (it == bodies_.end()) return false;
      const BodyRecord& record = it->second;
      if (!record.has_prev_pose) return false;
      if (record.desc.position.x != record.prev_position.x ||
          record.desc.position.y != record.prev_position.y ||
          record.desc.position.z != record.prev_position.z) {
        return false;
      }
      if (!quat_bitwise_equal(record.desc.orientation, record.prev_orientation)) {
        return false;
      }
      if (record.desc.shape.version != record.prev_shape_version) return false;
      // The body must be non-integrating: static, sleeping dynamic,
      // or kinematic at rest. (Bitwise pose equality already proves
      // identical geometry; this keeps the intent explicit.)
      if (record.desc.type == BodyType::Dynamic && !record.desc.sleeping) return false;
      if (record.desc.type == BodyType::Kinematic &&
          (record.desc.linear_velocity.x != 0.0f ||
           record.desc.linear_velocity.y != 0.0f ||
           record.desc.linear_velocity.z != 0.0f ||
           record.desc.angular_velocity.x != 0.0f ||
           record.desc.angular_velocity.y != 0.0f ||
           record.desc.angular_velocity.z != 0.0f)) {
        return false;
      }
      return regions_.find(world::chunk_of(record.desc.position)) != regions_.end();
    };
    for (const BroadphasePair& pair : input.pairs) {
      if (body_frozen(pair.a) && body_frozen(pair.b)) {
        ++frozen_pairs;
        auto idx = contact_index_.find(pair);
        if (idx != contact_index_.end()) {
          ContactManifold manifold = (*previous)[idx->second];
          manifold.generation_id = generation.generation;
          reused.push_back(std::move(manifold));
        }
      } else {
        active_pairs.push_back(pair);
      }
    }
    input.pairs = std::move(active_pairs);
  }
  auto result = narrowphase_.generate(input, narrowphase_config_);
  const double elapsed_ms =
      std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() -
                                                started)
          .count();
  if (!result) {
    narrowphase_status_ = result.error();
    narrowphase_metrics_ = narrowphase_.last_failed_metrics();
    narrowphase_metrics_.generate_ms = elapsed_ms;
    events_.push_back(PhysicsEvent{PhysicsEventKind::NarrowphaseGenerationFailed,
                                   step_index_ + 1, kInvalidBodyId,
                                   world::ChunkCoord{}});
    return;
  }
  narrowphase_status_ = ok_status();
  narrowphase_metrics_ = result.value().metrics;
  narrowphase_metrics_.generate_ms = elapsed_ms;
  std::vector<ContactManifold> manifolds = std::move(result.value().manifolds);
  if (!reused.empty()) {
    manifolds.insert(manifolds.end(), std::make_move_iterator(reused.begin()),
                     std::make_move_iterator(reused.end()));
    std::sort(manifolds.begin(), manifolds.end(),
              [](const ContactManifold& x, const ContactManifold& y) {
                return x.pair < y.pair;
              });
    narrowphase_metrics_.manifolds_published = manifolds.size();
    std::uint64_t points = 0;
    for (const ContactManifold& m : manifolds) points += m.points.size();
    narrowphase_metrics_.points_published = points;
  }
  narrowphase_metrics_.pairs_considered += frozen_pairs;
  if (dynamics_) dynamics_->metrics.pairs_reused_frozen += frozen_pairs;
  publish_contacts(std::move(manifolds));
  // Record poses for the next frozen check (only on success: the
  // published set describes exactly these poses).
  for (const NarrowphaseBodyInput& body : input.bodies) {
    auto it = bodies_.find(body.broadphase.id);
    if (it == bodies_.end()) continue;
    BodyRecord& record = it->second;
    record.has_prev_pose = true;
    record.prev_position = record.desc.position;
    record.prev_orientation = record.desc.orientation;
    record.prev_shape_version = record.desc.shape.version;
    record.prev_integrating =
        record.desc.type == BodyType::Dynamic && !record.desc.sleeping;
  }
}

void PhysicsWorld::publish_contacts(std::vector<ContactManifold> manifolds) {
  auto published = std::make_shared<const std::vector<ContactManifold>>(
      std::move(manifolds));
  std::map<BroadphasePair, std::size_t> index;
  for (std::size_t i = 0; i < published->size(); ++i) {
    index[(*published)[i].pair] = i;
  }
  std::lock_guard<std::mutex> lock(contacts_mutex_);
  contacts_ = std::move(published);
  contact_index_ = std::move(index);
}

std::size_t PhysicsWorld::invalidate_contacts_locked(
    BodyId body, ContactInvalidationReason reason) {
  std::lock_guard<std::mutex> lock(contacts_mutex_);
  ++invalidations_total_;
  ++invalidations_by_reason_[static_cast<std::size_t>(reason)];
  if (contacts_->empty()) return 0;
  std::vector<ContactManifold> kept;
  kept.reserve(contacts_->size());
  std::size_t removed = 0;
  for (const ContactManifold& manifold : *contacts_) {
    if (manifold.pair.a == body || manifold.pair.b == body) {
      ++removed;
      // WF-M5-007 P2 (design section 6.3): a region unload that
      // removes a contact marks the surviving partner
      // wake-relevant. The next dynamics evaluation wakes it
      // only if no remaining contact supports it; a supported
      // partner stays asleep. Partners unloaded later in the
      // same transaction are unregistered anyway, so marking
      // them is harmless.
      if (reason == ContactInvalidationReason::RegionUnloaded) {
        const BodyId partner = manifold.pair.a == body ? manifold.pair.b : manifold.pair.a;
        if (auto pit = bodies_.find(partner); pit != bodies_.end()) {
          pit->second.unload_wake_relevant = true;
        }
      }
    } else {
      kept.push_back(manifold);
    }
  }
  if (removed == 0) return 0;
  manifolds_invalidated_ += removed;
  auto published = std::make_shared<const std::vector<ContactManifold>>(
      std::move(kept));
  std::map<BroadphasePair, std::size_t> index;
  for (std::size_t i = 0; i < published->size(); ++i) {
    index[(*published)[i].pair] = i;
  }
  contacts_ = std::move(published);
  contact_index_ = std::move(index);
  PhysicsEvent event;
  event.kind = PhysicsEventKind::ContactsInvalidated;
  event.step_index = step_index_;
  event.body = body;
  event.region = world::ChunkCoord{};
  events_.push_back(event);
  return removed;
}

NarrowphaseMetrics PhysicsWorld::narrowphase_metrics() const {
  NarrowphaseMetrics metrics = narrowphase_metrics_;
  std::lock_guard<std::mutex> lock(contacts_mutex_);
  metrics.invalidations_total = invalidations_total_;
  metrics.invalidations_teleport =
      invalidations_by_reason_[static_cast<std::size_t>(
          ContactInvalidationReason::TeleportCommitted)];
  metrics.invalidations_destroyed =
      invalidations_by_reason_[static_cast<std::size_t>(
          ContactInvalidationReason::BodyDestroyed)];
  metrics.invalidations_shape_changed =
      invalidations_by_reason_[static_cast<std::size_t>(
          ContactInvalidationReason::ShapeChanged)];
  metrics.invalidations_world_changed =
      invalidations_by_reason_[static_cast<std::size_t>(
          ContactInvalidationReason::WorldInstanceChanged)];
  metrics.invalidations_region_unloaded =
      invalidations_by_reason_[static_cast<std::size_t>(
          ContactInvalidationReason::RegionUnloaded)];
  metrics.manifolds_invalidated = manifolds_invalidated_;
  return metrics;
}

Status PhysicsWorld::invalidate_contacts(BodyId body,
                                         ContactInvalidationReason reason) {
  if (Status status = require_running(); !status) return status;
  if (bodies_.find(body) == bodies_.end()) {
    return make_error(ErrorCode::NotFound,
                      "invalidate_contacts: body id is not registered");
  }
  invalidate_contacts_locked(body, reason);
  return ok_status();
}

std::shared_ptr<const std::vector<ContactManifold>> PhysicsWorld::contact_manifolds()
    const {
  std::lock_guard<std::mutex> lock(contacts_mutex_);
  return contacts_;
}

std::optional<ContactManifold> PhysicsWorld::contact_manifold(
    const BroadphasePair& pair) const {
  std::lock_guard<std::mutex> lock(contacts_mutex_);
  const auto normalized = make_broadphase_pair(pair.a, pair.b);
  if (!normalized.has_value()) return std::nullopt;
  auto it = contact_index_.find(normalized.value());
  if (it == contact_index_.end()) return std::nullopt;
  return (*contacts_)[it->second];
}

Status PhysicsWorld::set_narrowphase_config(const NarrowphaseConfig& config) {
  if (Status status = require_running(); !status) return status;
  if (Status status = validate_narrowphase_config(config); !status) return status;
  narrowphase_config_pending_ = config;
  return ok_status();
}

Result<RaycastResult> PhysicsWorld::raycast_exact(const RayQuery& query) const {
  if (Status status = require_running(); !status) return status.error();
  if (!std::isfinite(query.origin.x) || !std::isfinite(query.origin.y) ||
      !std::isfinite(query.origin.z) || !std::isfinite(query.direction.x) ||
      !std::isfinite(query.direction.y) || !std::isfinite(query.direction.z) ||
      query.direction.dot(query.direction) <= 0.0f ||
      !std::isfinite(query.max_distance_m) || query.max_distance_m < 0.0) {
    return make_error(ErrorCode::InvalidArgument,
                      "raycast_exact: origin/direction/max_distance invalid");
  }
  RayCandidateQuery candidates;
  candidates.origin = query.origin;
  candidates.direction = query.direction;
  // Broadphase screening takes the range literally; translate
  // the unbounded 0 into a large finite range.
  candidates.max_distance_m =
      query.max_distance_m > 0.0 ? query.max_distance_m : 1e9;
  candidates.max_results = 0;  // screen all, exact-test, then truncate
  auto screened = query_ray_candidates(candidates);
  if (!screened) return screened.error();
  RaycastResult result;
  result.generation = screened.value().generation;
  result.candidates_screened = screened.value().hits.size();
  const double max_distance =
      query.max_distance_m > 0.0 ? query.max_distance_m : 1e30;
  for (const SpatialQueryHit& hit : screened.value().hits) {
    auto record_it = bodies_.find(hit.body);
    if (record_it == bodies_.end()) continue;
    const BodyRecord& record = record_it->second;
    if (!record.desc.shape.valid()) continue;
    auto cooked = shapes_.cooked_shape(record.desc.shape);
    if (!cooked) continue;
    // Body-relative frame (WF-M5-007 P3): the body sits at the
    // frame origin; the ray origin is the double difference.
    const world::WorldPosition origin = record.desc.position;
    ShapeInstance instance;
    instance.shape = cooked.value().get();
    instance.position = to_region_local(record.desc.position, origin);
    instance.orientation = record.desc.orientation;
    const Vec3 local_origin = to_region_local(query.origin, origin);
    auto local_hit = raycast_shape(instance, local_origin, query.direction,
                                   static_cast<float>(max_distance));
    if (!local_hit) return local_hit.error();
    if (!local_hit.value().has_value()) continue;
    const LocalRayHit& found = local_hit.value().value();
    RayHit ray_hit;
    ray_hit.body = hit.body;
    ray_hit.distance = found.distance;
    ray_hit.point = to_world(found.point, origin);
    ray_hit.normal = found.normal;
    ray_hit.feature_id = found.feature_id;
    ray_hit.sub_shape = found.sub_shape;
    ray_hit.started_inside = found.started_inside;
    result.hits.push_back(ray_hit);
  }
  std::sort(result.hits.begin(), result.hits.end(),
            [](const RayHit& a, const RayHit& b) {
              if (a.distance != b.distance) return a.distance < b.distance;
              return a.body < b.body;
            });
  if (query.max_results > 0 && result.hits.size() > query.max_results) {
    result.hits.resize(query.max_results);
    result.truncated = true;
  }
  return result;
}

namespace {

// World-space AABB of a placed cooked shape; unbounded shapes
// (Plane) get a huge finite box around the placement so broadphase
// screening stays literal (same convention as raycast_exact).
BroadphaseAabb placed_shape_aabb(const CookedShape& shape,
                                 const world::WorldPosition& position,
                                 const Quat& orientation) {
  const world::WorldPosition origin = position;
  const Vec3 local = to_region_local(position, origin);
  auto bounds = shape_world_bounds(shape, local, orientation);
  BroadphaseAabb box;
  if (!bounds) {
    box.min = world::WorldPosition{position.x - 1e9, position.y - 1e9,
                                   position.z - 1e9};
    box.max = world::WorldPosition{position.x + 1e9, position.y + 1e9,
                                   position.z + 1e9};
    return box;
  }
  box.min = to_world(bounds.value().min, origin);
  box.max = to_world(bounds.value().max, origin);
  return box;
}

bool finite_world(const world::WorldPosition& p) {
  return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
}

}  // namespace

Result<OverlapExactResult> PhysicsWorld::overlap_exact(
    const OverlapExactQuery& query) const {
  if (Status status = require_running(); !status) return status.error();
  if (!query.shape.valid() || !finite_world(query.position) ||
      !std::isfinite(query.orientation.x) || !std::isfinite(query.orientation.y) ||
      !std::isfinite(query.orientation.z) || !std::isfinite(query.orientation.w)) {
    return make_error(ErrorCode::InvalidArgument,
                      "overlap_exact: shape/position/orientation invalid");
  }
  auto cooked = shapes_.cooked_shape(query.shape);
  if (!cooked) return cooked.error();
  AabbQuery screening;
  screening.bounds =
      placed_shape_aabb(*cooked.value(), query.position, query.orientation);
  screening.max_results = 0;
  auto screened = query_aabb(screening);
  if (!screened) return screened.error();
  OverlapExactResult result;
  result.generation = screened.value().generation;
  result.candidates_screened = screened.value().hits.size();
  for (const SpatialQueryHit& hit : screened.value().hits) {
    auto record_it = bodies_.find(hit.body);
    if (record_it == bodies_.end()) continue;
    const BodyRecord& record = record_it->second;
    if (!record.desc.shape.valid()) continue;
    auto body_cooked = shapes_.cooked_shape(record.desc.shape);
    if (!body_cooked) continue;
    // Pair-relative frame (WF-M5-007 P3, TD-M5-007-01).
    const world::WorldPosition origin{
        (query.position.x + record.desc.position.x) * 0.5,
        (query.position.y + record.desc.position.y) * 0.5,
        (query.position.z + record.desc.position.z) * 0.5};
    ShapeInstance query_inst;
    query_inst.shape = cooked.value().get();
    query_inst.position = to_region_local(query.position, origin);
    query_inst.orientation = query.orientation;
    ShapeInstance body_inst;
    body_inst.shape = body_cooked.value().get();
    body_inst.position = to_region_local(record.desc.position, origin);
    body_inst.orientation = record.desc.orientation;
    auto overlap = overlap_pair(query_inst, body_inst, narrowphase_config_);
    if (!overlap) return overlap.error();
    if (!overlap.value().overlapping) continue;
    OverlapHit out;
    out.body = hit.body;
    out.separation = overlap.value().separation;
    out.normal = overlap.value().normal;
    result.hits.push_back(out);
  }
  std::sort(result.hits.begin(), result.hits.end(),
            [](const OverlapHit& a, const OverlapHit& b) {
              if (a.separation != b.separation) return a.separation < b.separation;
              return a.body < b.body;
            });
  if (query.max_results > 0 && result.hits.size() > query.max_results) {
    result.hits.resize(query.max_results);
    result.truncated = true;
  }
  return result;
}

Result<ShapeCastResult> PhysicsWorld::shapecast_exact(
    const ShapeCastQuery& query) const {
  if (Status status = require_running(); !status) return status.error();
  if (!query.shape.valid() || !finite_world(query.position) ||
      !std::isfinite(query.orientation.x) || !std::isfinite(query.orientation.y) ||
      !std::isfinite(query.orientation.z) || !std::isfinite(query.orientation.w) ||
      !std::isfinite(query.direction.x) || !std::isfinite(query.direction.y) ||
      !std::isfinite(query.direction.z) ||
      query.direction.dot(query.direction) <= 0.0f ||
      !std::isfinite(query.max_distance_m) || query.max_distance_m < 0.0) {
    return make_error(ErrorCode::InvalidArgument,
                      "shapecast_exact: shape/position/direction invalid");
  }
  auto cooked = shapes_.cooked_shape(query.shape);
  if (!cooked) return cooked.error();
  const ShapeKind cast_kind = cooked.value()->kind;
  if (cast_kind == ShapeKind::TriangleMesh || cast_kind == ShapeKind::HeightField ||
      cast_kind == ShapeKind::Plane) {
    return make_error(ErrorCode::InvalidArgument,
                      std::string("shapecast_exact: surface shapes are not cast "
                                  "volumes: ") +
                          to_string(cast_kind));
  }
  const Vec3 dir = query.direction.normalized();
  const double max_distance =
      query.max_distance_m > 0.0 ? query.max_distance_m : 1e9;
  const world::WorldPosition end_position{
      query.position.x + dir.x * max_distance,
      query.position.y + dir.y * max_distance,
      query.position.z + dir.z * max_distance};
  AabbQuery screening;
  screening.bounds =
      placed_shape_aabb(*cooked.value(), query.position, query.orientation)
          .united(placed_shape_aabb(*cooked.value(), end_position,
                                    query.orientation));
  screening.max_results = 0;
  auto screened = query_aabb(screening);
  if (!screened) return screened.error();
  ShapeCastResult result;
  result.generation = screened.value().generation;
  result.candidates_screened = screened.value().hits.size();
  for (const SpatialQueryHit& hit : screened.value().hits) {
    auto record_it = bodies_.find(hit.body);
    if (record_it == bodies_.end()) continue;
    const BodyRecord& record = record_it->second;
    if (!record.desc.shape.valid()) continue;
    auto body_cooked = shapes_.cooked_shape(record.desc.shape);
    if (!body_cooked) continue;
    // Pair-relative frame (WF-M5-007 P3, TD-M5-007-01).
    const world::WorldPosition origin{
        (query.position.x + record.desc.position.x) * 0.5,
        (query.position.y + record.desc.position.y) * 0.5,
        (query.position.z + record.desc.position.z) * 0.5};
    ShapeInstance cast_inst;
    cast_inst.shape = cooked.value().get();
    cast_inst.position = to_region_local(query.position, origin);
    cast_inst.orientation = query.orientation;
    ShapeInstance body_inst;
    body_inst.shape = body_cooked.value().get();
    body_inst.position = to_region_local(record.desc.position, origin);
    body_inst.orientation = record.desc.orientation;
    auto cast = shapecast_pair(cast_inst, dir, static_cast<float>(max_distance),
                               body_inst, narrowphase_config_);
    if (!cast) return cast.error();
    if (!cast.value().has_value()) continue;
    const ShapeCastHit& found = cast.value().value();
    ShapeCastWorldHit out;
    out.body = hit.body;
    out.distance = found.distance;
    out.point = to_world(found.point, origin);
    out.normal = found.normal;
    out.feature_id = found.feature_id;
    out.sub_shape = found.sub_shape;
    out.started_overlapping = found.started_overlapping;
    result.hits.push_back(out);
  }
  std::sort(result.hits.begin(), result.hits.end(),
            [](const ShapeCastWorldHit& a, const ShapeCastWorldHit& b) {
              if (a.distance != b.distance) return a.distance < b.distance;
              return a.body < b.body;
            });
  if (query.max_results > 0 && result.hits.size() > query.max_results) {
    result.hits.resize(query.max_results);
    result.truncated = true;
  }
  return result;
}

Result<SpatialQueryResult> PhysicsWorld::query_aabb(const AabbQuery& query) const {
  if (Status status = require_running(); !status) return status.error();
  return broadphase_.query_aabb(query);
}

Result<SpatialQueryResult> PhysicsWorld::query_overlap(const OverlapQuery& query) const {
  if (Status status = require_running(); !status) return status.error();
  return broadphase_.query_overlap(query);
}

Result<SpatialQueryResult> PhysicsWorld::query_sphere(const SphereQuery& query) const {
  if (Status status = require_running(); !status) return status.error();
  return broadphase_.query_sphere(query);
}

Result<SpatialQueryResult> PhysicsWorld::query_ray_candidates(
    const RayCandidateQuery& query) const {
  if (Status status = require_running(); !status) return status.error();
  return broadphase_.query_ray_candidates(query);
}

Result<SpatialQueryResult> PhysicsWorld::query_shape_candidates(
    const ShapeCandidateQuery& query) const {
  if (Status status = require_running(); !status) return status.error();
  return broadphase_.query_shape_candidates(query);
}

std::vector<BodyId> PhysicsWorld::generation_unavailable_shape_bodies(
    const BroadphaseAabb& bounds, world::ChunkCoord destination_region,
    BodyId exclude) const {
  std::vector<BodyId> result;
  for (const BroadphaseBodyInput& body : last_broadphase_snapshot_.bodies) {
    if (body.id == exclude) continue;
    // Only bodies carrying a shape handle whose geometry is
    // unavailable (stale revision / not cooked) are excluded
    // from the generation index as ShapeNotReady. No-shape
    // bodies are a separate, already-honest class.
    if (!body.shape.valid() || body.shape_ready) continue;
    const bool overlaps = body.aabb.overlaps(bounds);
    const bool region_member =
        std::find(body.registered_regions.begin(),
                  body.registered_regions.end(),
                  destination_region) != body.registered_regions.end();
    if (overlaps || region_member) result.push_back(body.id);
  }
  std::sort(result.begin(), result.end());
  return result;
}

// --- Events -------------------------------------------------------------------

std::vector<PhysicsEvent> PhysicsWorld::drain_events() {
  std::vector<PhysicsEvent> drained = std::move(events_);
  events_.clear();
  std::stable_sort(drained.begin(), drained.end(), [](const PhysicsEvent& a,
                                                       const PhysicsEvent& b) {
    if (a.step_index != b.step_index) return a.step_index < b.step_index;
    return a.body < b.body;
  });
  return drained;
}

// --- Persistence seams -----------------------------------------------------------

Result<PhysicsChunkState> PhysicsWorld::capture_chunk_state(world::ChunkCoord coord) const {
  if (Status status = require_running(); !status) return status.error();
  return capture_locked_result(coord);
}

namespace {

// Converts a captured controller record back to controller types
// and validates every field by name (WF-M5-007 P1). Returns the
// config/input pair on success.
Status character_record_to_config(const PhysicsCharacterRecord& record,
                                  CharacterConfig& config,
                                  CharacterInput& input) {
  config.max_speed_mps = record.max_speed_mps;
  config.max_acceleration_mps2 = record.max_acceleration_mps2;
  config.air_acceleration_mps2 = record.air_acceleration_mps2;
  config.jump_speed_mps = record.jump_speed_mps;
  config.gravity_scale = record.gravity_scale;
  config.max_fall_speed_mps = record.max_fall_speed_mps;
  config.max_slope_degrees = record.max_slope_degrees;
  config.step_height_m = record.step_height_m;
  config.snap_distance_m = record.snap_distance_m;
  config.skin_width_m = record.skin_width_m;
  config.mass_kg = record.mass_kg;
  config.max_slide_iterations = record.max_slide_iterations;
  config.stick_speed_mps = record.stick_speed_mps;
  if (Status status = validate_character_config(config); !status) return status;
  input.wish_velocity = record.wish_velocity;
  input.jump_requested = record.jump_requested;
  if (Status status = validate_character_input(input); !status) return status;
  auto finite3 = [](const std::array<double, 3>& v) {
    return std::isfinite(v[0]) && std::isfinite(v[1]) && std::isfinite(v[2]);
  };
  if (!finite3(record.own_velocity) || !finite3(record.actual_velocity) ||
      !finite3(record.carry_velocity)) {
    return make_error(ErrorCode::InvalidArgument,
                      "captured character velocities must be finite");
  }
  if (!std::isfinite(record.ground_normal.x) ||
      !std::isfinite(record.ground_normal.y) ||
      !std::isfinite(record.ground_normal.z) ||
      record.ground_normal.length() <= 0.0f) {
    return make_error(ErrorCode::InvalidArgument,
                      "captured character ground normal must be finite and nonzero");
  }
  if (!std::isfinite(record.ground_slope_degrees) ||
      record.ground_slope_degrees < 0.0 || record.ground_slope_degrees > 180.0) {
    return make_error(ErrorCode::InvalidArgument,
                      "captured character ground slope out of range");
  }
  if (record.ground_surface_type < 0 ||
      record.ground_surface_type > static_cast<int>(SurfaceType::Custom)) {
    return make_error(ErrorCode::InvalidArgument,
                      "captured character surface type out of range");
  }
  if (!std::isfinite(record.last_push_impulse_ns) ||
      record.last_push_impulse_ns < 0.0 ||
      !std::isfinite(record.last_landing_impact_mps) ||
      record.last_landing_impact_mps < 0.0) {
    return make_error(ErrorCode::InvalidArgument,
                      "captured character counters must be finite and >= 0");
  }
  // Teleport audit state (E-006): policy is -1 (none) or a
  // TeleportVelocityPolicy value; applied velocity and position
  // must be finite so a tampered record cannot smuggle NaN
  // audit state into the live controller.
  if (record.last_teleport_policy < -1 ||
      record.last_teleport_policy >
          static_cast<int>(TeleportVelocityPolicy::Transform) ||
      !finite3(record.last_teleport_applied_velocity) ||
      !std::isfinite(record.last_teleport_position.x) ||
      !std::isfinite(record.last_teleport_position.y) ||
      !std::isfinite(record.last_teleport_position.z)) {
    return make_error(ErrorCode::InvalidArgument,
                      "captured character teleport audit state is invalid");
  }
  return ok_status();
}

bool character_castable_kind(ShapeKind kind) {
  return kind == ShapeKind::Sphere || kind == ShapeKind::Box ||
         kind == ShapeKind::Capsule || kind == ShapeKind::ConvexHull ||
         kind == ShapeKind::Compound;
}

}  // namespace

Status PhysicsWorld::restore_chunk_state(const PhysicsChunkState& state) {
  if (Status status = require_running(); !status) return status;
  if (state.version < kPhysicsStateMinSupportedVersion ||
      state.version > kPhysicsStateVersion) {
    return make_error(ErrorCode::ParseError,
                      "unsupported physics chunk state version " +
                          std::to_string(state.version));
  }
  // Explicit migrations, never silent reinterpretation:
  // - v1 predates velocities/sleep/bounds/character data: zero
  //   velocity, awake, point bounds, not a character.
  // - v2 predates controller capture (WF-M5-007 P1): character
  //   bodies restore unattached; no controller state is fabricated.
  const bool migrated_v1 = state.version == 1;
  struct PendingRestore {
    BodyDesc desc;
    std::optional<PhysicsCharacterRecord> character_state;
  };
  std::vector<PendingRestore> pending;
  pending.reserve(state.bodies.size());
  for (const PhysicsBodyRecord& body : state.bodies) {
    PendingRestore entry;
    BodyDesc& desc = entry.desc;
    desc.id = body.id;
    desc.type = body.type;
    desc.position = body.position;
    desc.orientation = body.orientation;
    desc.shape = body.shape;
    desc.material = body.material;
    desc.filter = body.filter;
    desc.persistent = true;
    if (!migrated_v1) {
      desc.linear_velocity = body.linear_velocity;
      desc.angular_velocity = body.angular_velocity;
      desc.sleeping = body.sleeping;
      desc.sleep_timer_seconds = body.sleep_timer_seconds;
      desc.collider_half_extents = body.collider_half_extents;
      desc.character = body.character;
      desc.character_interaction = body.character_interaction;
      entry.character_state = body.character_state;
    }
    pending.push_back(std::move(entry));
  }
  // Validate everything before registering anything (atomic
  // restore): duplicates against the registry and within the
  // state itself, full descriptor validation (shape
  // registered/cooked/current-version, kind rules, bounds
  // cross-check, reserved terrain namespace), and controller
  // record validation incl. castable-shape proof. Migrated v1
  // records carry point bounds, so a v1 record with a shape fails
  // the bounds cross-check by name.
  std::unordered_set<BodyId, BodyIdHash> seen;
  for (const PendingRestore& entry : pending) {
    const BodyDesc& desc = entry.desc;
    if (!seen.insert(desc.id).second || bodies_.find(desc.id) != bodies_.end()) {
      return make_error(ErrorCode::AlreadyExists,
                        "captured body id is already registered (no duplication)");
    }
    if (Status status = validate_body_desc(desc, false); !status) return status;
    if (entry.character_state.has_value()) {
      const PhysicsCharacterRecord& record = entry.character_state.value();
      if (record.body != desc.id) {
        return make_error(ErrorCode::InvalidArgument,
                          "captured character record body id does not match its "
                          "body record");
      }
      if (!desc.character || desc.type != BodyType::Kinematic) {
        return make_error(ErrorCode::InvalidArgument,
                          "captured character record on a non-character body");
      }
      CharacterConfig config;
      CharacterInput input;
      if (Status status = character_record_to_config(record, config, input);
          !status) {
        return status;
      }
      auto cooked = shapes_.cooked_shape(desc.shape);
      if (!cooked) return cooked.error();
      if (!character_castable_kind(cooked.value()->kind)) {
        return make_error(ErrorCode::InvalidArgument,
                          "captured character shape is not a cast volume");
      }
    }
  }
  // Region body budget (WF-M5-007 P3): restore is all-or-nothing
  // under budget pressure — if the chunk's bodies do not fit,
  // nothing registers and the caller retains the captured state.
  {
    std::size_t homed_here = 0;
    for (const PendingRestore& entry : pending) {
      if (world::chunk_of(entry.desc.position) == state.coord) ++homed_here;
    }
    if (auto refusal = body_budget_refusal(state.coord, pending.size(),
                                           homed_here)) {
      ++body_budget_rejections_;
      return refusal->error;
    }
  }
  // WF-M5-008 P2: restore re-materializes captured state; it is
  // not a new physics mutation. Suppress save-version bumps
  // through commit/rollback and restore the coord's version pair
  // on success (a disk-loaded chunk stays clean; an
  // unload-captured chunk keeps its dirty version until saved).
  const ChunkSaveVersions prior_versions = chunk_save_versions(state.coord);
  save_bump_suppressed_ = true;
  struct SuppressGuard {
    bool& flag;
    ~SuppressGuard() { flag = false; }
  } suppress_guard{save_bump_suppressed_};
  // Commit: register every body, then attach controllers. Any
  // failure rolls the whole restore back (reverse unregister), so
  // a failed restore registers nothing — the prepare/commit/
  // rollback boundary WF-M5-007 P1 requires.
  std::vector<BodyId> registered;
  auto rollback = [&]() {
    for (auto it = registered.rbegin(); it != registered.rend(); ++it) {
      unregister_locked(*it, ContactInvalidationReason::WorldInstanceChanged);
    }
  };
  for (const PendingRestore& entry : pending) {
    if (Status status = register_body_internal(entry.desc, false); !status) {
      rollback();
      return status;
    }
    registered.push_back(entry.desc.id);
  }
  for (const PendingRestore& entry : pending) {
    if (!entry.character_state.has_value()) continue;
    const PhysicsCharacterRecord& record = entry.character_state.value();
    CharacterConfig config;
    CharacterInput input;
    (void)character_record_to_config(record, config, input);  // validated above
    if (Status status = attach_character(entry.desc.id, config); !status) {
      rollback();
      return status;
    }
    CharacterRecord& live = characters_.at(entry.desc.id);
    live.input = input;
    live.own_velocity = record.own_velocity;
    live.actual_velocity = record.actual_velocity;
    live.carry_velocity = record.carry_velocity;
    live.slope_contact = record.slope_contact;
    live.ceiling_contact = record.ceiling_contact;
    live.stuck = record.stuck;
    live.ground_normal = record.ground_normal;
    live.ground_slope_degrees = record.ground_slope_degrees;
    live.ground_surface_type =
        static_cast<SurfaceType>(record.ground_surface_type);
    live.edge_support_active = record.edge_support_active;
    live.config_applied_step = record.config_applied_step;
    live.steps_moved = record.steps_moved;
    live.contacts_total = record.contacts_total;
    live.pushes_total = record.pushes_total;
    live.last_push_impulse_ns = record.last_push_impulse_ns;
    live.depenetration_failures = record.depenetration_failures;
    live.query_failures = record.query_failures;
    live.jump_requests_ignored = record.jump_requests_ignored;
    live.landings = record.landings;
    live.last_landing_impact_mps = record.last_landing_impact_mps;
    live.teleports_total = record.teleports_total;
    live.last_teleport_step = record.last_teleport_step;
    live.last_teleport_policy = record.last_teleport_policy;
    live.last_teleport_applied_velocity =
        record.last_teleport_applied_velocity;
    live.last_teleport_position = record.last_teleport_position;
    // Ground reference: restored exactly when the ground body is
    // live (same chunk, terrain, or a surviving neighbor). A
    // ground body that did not survive is stale: the character
    // re-probes next phase instead of carrying from a ghost.
    if (record.grounded && record.ground_body.valid() &&
        bodies_.find(record.ground_body) != bodies_.end()) {
      live.grounded = true;
      live.ground_body = record.ground_body;
    } else {
      live.grounded = false;
      live.ground_body = kInvalidBodyId;
    }
  }
  // Restored bodies re-enter the world: any manifold left over
  // from a previous incarnation of the same BodyId is stale.
  for (const PendingRestore& entry : pending) {
    invalidate_contacts_locked(entry.desc.id,
                               ContactInvalidationReason::WorldInstanceChanged);
  }
  ++chunk_states_restored_;
  // WF-M5-008 P2: settle restored bodies' save fingerprints
  // (character fields attached after registration) and restore
  // the coord's pre-restore version pair.
  for (const PendingRestore& entry : pending) {
    if (auto it = bodies_.find(entry.desc.id); it != bodies_.end()) {
      refresh_body_save_fingerprint(it->second);
    }
  }
  save_versions_[state.coord] = prior_versions;
  // The restored state is live now; a retained copy for the same
  // coord is superseded.
  captured_.erase(state.coord);
  // WF-M6-006: published contact manifolds are solver state
  // the capture does not carry; the next substep must
  // republish them from the restored poses (see
  // run_dynamics_substep).
  contacts_need_republish_ = true;
  if (auto rt = region_runtime_.find(state.coord); rt != region_runtime_.end()) {
    rt->second.restore_pending = false;
  }
  // Warm-start entries re-enter the solver cache (WF-M5-008
  // P3): appended and stable-sorted by key so duplicate-key
  // resolution matches the captured order. Entries whose
  // contact never rebuilds are dropped by the next cache
  // rebuild; entries are derived solver state, never a
  // substitute for body records.
  if (!state.warm_entries.empty()) {
    if (!dynamics_) dynamics_ = std::make_unique<DynamicsState>();
    auto& cache = dynamics_->warm_cache;
    cache.reserve(cache.size() + state.warm_entries.size());
    // WF-M6-006 (S5-ROLL s.5.3): recover each entry's contact
    // pair identity from the persistent points sharing its
    // key. WarmStartEntry records carry no pair ids, and
    // chunk capture partitions cache entries by pair_a's
    // home chunk — without this, restored entries are
    // invisible to a pre-step re-capture (materialization
    // omission: load -> save without stepping would drop
    // the warm state).
    std::unordered_map<std::uint64_t, BroadphasePair> pair_by_key;
    pair_by_key.reserve(state.persistent_points.size());
    for (const PersistentPointRecord& rec : state.persistent_points) {
      pair_by_key.emplace(rec.key, BroadphasePair{rec.pair_a, rec.pair_b});
    }
    for (const WarmStartEntry& entry : state.warm_entries) {
      detail::CachedImpulse cached;
      cached.n = entry.normal_impulse;
      cached.t1 = entry.tangent1_impulse;
      cached.t2 = entry.tangent2_impulse;
      cached.revision_a = entry.surface_revision_a;
      cached.revision_b = entry.surface_revision_b;
      if (auto it = pair_by_key.find(entry.key); it != pair_by_key.end()) {
        cached.pair_a = it->second.a;
        cached.pair_b = it->second.b;
      }
      cache.push_back({entry.key, cached});
    }
    std::stable_sort(cache.begin(), cache.end(),
                     [](const auto& x, const auto& y) { return x.first < y.first; });
  }
  if (!state.persistent_points.empty()) {
    if (!dynamics_) dynamics_ = std::make_unique<DynamicsState>();
    auto& points = dynamics_->persistent_points;
    points.reserve(points.size() + state.persistent_points.size());
    for (const PersistentPointRecord& rec : state.persistent_points) {
      detail::PersistentPoint point;
      point.key = rec.key;
      point.pair = BroadphasePair{rec.pair_a, rec.pair_b};
      point.sub_a = rec.sub_a;
      point.sub_b = rec.sub_b;
      point.feature_id = rec.feature_id;
      point.normal = detail::Vec3d{rec.normal[0], rec.normal[1], rec.normal[2]};
      point.anchor_a = detail::Vec3d{rec.anchor_a[0], rec.anchor_a[1], rec.anchor_a[2]};
      point.anchor_b = detail::Vec3d{rec.anchor_b[0], rec.anchor_b[1], rec.anchor_b[2]};
      point.sep0 = rec.separation;
      point.pa0 = detail::Vec3d{rec.world_anchor_a[0], rec.world_anchor_a[1],
                                rec.world_anchor_a[2]};
      point.pb0 = detail::Vec3d{rec.world_anchor_b[0], rec.world_anchor_b[1],
                                rec.world_anchor_b[2]};
      point.revision_a = rec.surface_revision_a;
      point.revision_b = rec.surface_revision_b;
      points.push_back(point);
    }
  }
  emit(PhysicsEventKind::ChunkStateRestored, kInvalidBodyId, state.coord);
  return ok_status();
}

// --- Disk persistence (WF-M5-008 P2) --------------------------------------

namespace {

// FNV-1a fingerprint over every capture-relevant field. Any field
// the disk format persists must be covered here, or a mutation of
// it could go unsaved (design s.15.5).
struct FingerprintWriter {
  std::uint64_t hash = 1469598103934665603ull;
  void bytes(const void* data, std::size_t size) {
    const auto* p = static_cast<const std::uint8_t*>(data);
    for (std::size_t i = 0; i < size; ++i) {
      hash ^= p[i];
      hash *= 1099511628211ull;
    }
  }
  void u64(std::uint64_t value) { bytes(&value, sizeof(value)); }
  void u32(std::uint32_t value) { bytes(&value, sizeof(value)); }
  void boolean(bool value) { u32(value ? 1u : 0u); }
  void f64(double value) {
    std::uint64_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    u64(bits);
  }
  void f32(float value) {
    std::uint32_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    u32(bits);
  }
  void vec3(const Vec3& v) {
    f32(v.x);
    f32(v.y);
    f32(v.z);
  }
  void vec3d(const std::array<double, 3>& v) {
    f64(v[0]);
    f64(v[1]);
    f64(v[2]);
  }
  void position(const world::WorldPosition& p) {
    f64(p.x);
    f64(p.y);
    f64(p.z);
  }
};

}  // namespace

void PhysicsWorld::bump_save_version(world::ChunkCoord coord) {
  if (save_bump_suppressed_) {
    return;
  }
  ChunkSaveVersions& versions = save_versions_[coord];
  if (versions.physics_version == std::numeric_limits<std::uint64_t>::max()) {
    // uint64 version exhaustion is a named refusal at save time,
    // never a silent wrap to a clean-looking version (s.15.5).
    save_version_overflow_ = true;
    return;
  }
  ++versions.physics_version;
}

std::uint64_t PhysicsWorld::body_save_fingerprint(const BodyRecord& record) const {
  FingerprintWriter w;
  const BodyDesc& desc = record.desc;
  w.u32(static_cast<std::uint32_t>(desc.type));
  w.boolean(desc.persistent);
  w.position(desc.position);
  w.f32(desc.orientation.x);
  w.f32(desc.orientation.y);
  w.f32(desc.orientation.z);
  w.f32(desc.orientation.w);
  w.bytes(desc.shape.content_hash.data(), desc.shape.content_hash.size());
  w.u32(desc.shape.version);
  w.f32(desc.material.static_friction);
  w.f32(desc.material.dynamic_friction);
  w.f32(desc.material.restitution);
  w.f32(desc.material.density);
  w.u32(desc.filter.layer);
  w.u32(desc.filter.mask);
  w.vec3(desc.collider_half_extents);
  w.boolean(desc.character);
  w.boolean(desc.character_interaction.has_value());
  if (desc.character_interaction.has_value()) {
    w.u32(static_cast<std::uint32_t>(desc.character_interaction->mode));
    w.f32(desc.character_interaction->max_push_impulse_ns);
    w.boolean(desc.character_interaction->emit_contact_event);
  }
  w.vec3(desc.linear_velocity);
  w.vec3(desc.angular_velocity);
  w.boolean(desc.sleeping);
  w.f64(desc.sleep_timer_seconds);
  if (auto it = characters_.find(desc.id); it != characters_.end()) {
    const CharacterRecord& c = it->second;
    w.boolean(true);
    w.f64(c.config.max_speed_mps);
    w.f64(c.config.max_acceleration_mps2);
    w.f64(c.config.air_acceleration_mps2);
    w.f64(c.config.jump_speed_mps);
    w.f64(c.config.gravity_scale);
    w.f64(c.config.max_fall_speed_mps);
    w.f64(c.config.max_slope_degrees);
    w.f64(c.config.step_height_m);
    w.f64(c.config.snap_distance_m);
    w.f64(c.config.skin_width_m);
    w.f64(c.config.mass_kg);
    w.u32(c.config.max_slide_iterations);
    w.f64(c.config.stick_speed_mps);
    w.vec3(c.input.wish_velocity);
    w.boolean(c.input.jump_requested);
    w.vec3d(c.own_velocity);
    w.vec3d(c.actual_velocity);
    w.vec3d(c.carry_velocity);
    w.boolean(c.grounded);
    w.boolean(c.slope_contact);
    w.boolean(c.ceiling_contact);
    w.boolean(c.stuck);
    w.u64(c.ground_body.high);
    w.u64(c.ground_body.low);
    w.vec3(c.ground_normal);
    w.f64(c.ground_slope_degrees);
    w.u32(static_cast<std::uint32_t>(c.ground_surface_type));
    w.u64(c.config_applied_step);
    w.u64(c.steps_moved);
    w.u64(c.contacts_total);
    w.u64(c.pushes_total);
    w.f64(c.last_push_impulse_ns);
    w.u64(c.depenetration_failures);
    w.u64(c.query_failures);
    w.u64(c.jump_requests_ignored);
    w.u64(c.landings);
    w.f64(c.last_landing_impact_mps);
    w.u64(c.teleports_total);
    w.u64(c.last_teleport_step);
    w.u32(static_cast<std::uint32_t>(c.last_teleport_policy));
    w.vec3d(c.last_teleport_applied_velocity);
    w.position(c.last_teleport_position);
    w.boolean(c.edge_support_active);
  } else {
    w.boolean(false);
  }
  return w.hash;
}

void PhysicsWorld::refresh_body_save_fingerprint(BodyRecord& record) {
  const std::uint64_t fingerprint = body_save_fingerprint(record);
  const world::ChunkCoord home = world::chunk_of(record.desc.position);
  if (record.save_fingerprint_valid && fingerprint != record.save_fingerprint) {
    bump_save_version(home);
    if (!(record.save_home == home)) {
      bump_save_version(record.save_home);
    }
  }
  record.save_fingerprint = fingerprint;
  record.save_fingerprint_valid = true;
  record.save_home = home;
}

void PhysicsWorld::retain_shape_bytes(ShapeHandle handle) {
  if (auto bytes = shapes_.canonical_bytes(handle); bytes) {
    retained_shape_bytes_[handle.content_hash] = bytes.value();
  }
}

void PhysicsWorld::retain_shape_bytes(const std::array<std::uint8_t, 32>& content_hash,
                                      const std::vector<std::uint8_t>& bytes) {
  retained_shape_bytes_[content_hash] = bytes;
}

PhysicsWorld::ChunkSaveVersions PhysicsWorld::chunk_save_versions(
    world::ChunkCoord coord) const {
  auto it = save_versions_.find(coord);
  // A chunk with no version record has no physics state and is
  // not save-dirty (records are created by the first mutation).
  return it == save_versions_.end() ? ChunkSaveVersions{0, 0} : it->second;
}

std::vector<world::ChunkCoord> PhysicsWorld::physics_dirty_chunks() const {
  std::vector<world::ChunkCoord> out;
  for (const auto& [coord, versions] : save_versions_) {
    if (versions.dirty()) {
      out.push_back(coord);
    }
  }
  return out;
}

Result<PhysicsWorld::PhysicsSavePlan> PhysicsWorld::begin_physics_save() {
  if (Status status = require_running(); !status) return status.error();
  if (in_step_) {
    return make_error(ErrorCode::Unavailable,
                      "physics save cannot begin mid-step; saves capture at a "
                      "step boundary");
  }
  if (save_in_progress_) {
    return make_error(ErrorCode::Unavailable,
                      "a physics save transaction is already in progress "
                      "(whole-save and single-chunk saves are mutually "
                      "exclusive)");
  }
  if (save_version_overflow_) {
    return make_error(ErrorCode::Internal,
                      "physics save version overflow: a chunk physics_version "
                      "reached UINT64_MAX; refusing to wrap");
  }
  PhysicsSavePlan plan;
  plan.snapshot_step = step_index_;
  plan.dirty_chunks = physics_dirty_chunks();
  for (world::ChunkCoord coord : plan.dirty_chunks) {
    plan.snapshot_versions[coord] = chunk_save_versions(coord).physics_version;
  }
  plan.pending_teleport_commits = teleport_queue_.size();
  for (const auto& [id, record] : bodies_) {
    (void)id;
    if (!record.desc.persistent) {
      ++plan.nonpersistent_bodies_excluded;
    }
  }
  save_in_progress_ = true;
  return plan;
}

Result<PhysicsWorld::PhysicsSaveSnapshot> PhysicsWorld::capture_save_snapshot(
    world::ChunkCoord coord) {
  if (!save_in_progress_) {
    return make_error(ErrorCode::Unavailable,
                      "capture_save_snapshot requires an active save transaction");
  }
  // Live capture covers registered bodies; retained un-restored
  // records merge in (same rule as region unload) so a chunk
  // whose restore is pending never loses bodies to a save.
  auto captured = capture_locked_result(coord);
  if (!captured) {
    return captured.error();
  }
  // Move, never copy: a record-vector copy would double the
  // snapshot working set against the S21 peak bound.
  PhysicsChunkState state = std::move(captured.value());
  if (auto retained = captured_.find(coord); retained != captured_.end()) {
    state.bodies.reserve(state.bodies.size() + retained->second.bodies.size());
    std::unordered_set<BodyId, BodyIdHash> live_ids;
    for (const PhysicsBodyRecord& body : state.bodies) {
      live_ids.insert(body.id);
    }
    for (const PhysicsBodyRecord& body : retained->second.bodies) {
      if (live_ids.find(body.id) == live_ids.end()) {
        state.bodies.push_back(body);
      }
    }
    std::sort(state.bodies.begin(), state.bodies.end(),
              [](const PhysicsBodyRecord& a, const PhysicsBodyRecord& b) {
                return a.id < b.id;
              });
  }
  PhysicsSaveSnapshot snapshot;
  snapshot.coord = coord;
  // Materialize the version record so the snapshot version is
  // >= 1 and the commit can advance saved_version to it.
  snapshot.snapshot_version = save_versions_[coord].physics_version;
  snapshot.state =
      std::make_shared<const PhysicsChunkState>(std::move(state));
  return snapshot;
}

Status PhysicsWorld::commit_physics_save(const PhysicsSavePlan& plan) {
  if (!save_in_progress_) {
    return make_error(ErrorCode::Unavailable,
                      "commit_physics_save requires an active save transaction");
  }
  for (const auto& [coord, version] : plan.snapshot_versions) {
    ChunkSaveVersions& versions = save_versions_[coord];
    // Advance only to the snapshot version: mutations after the
    // snapshot keep physics_version ahead and stay dirty.
    versions.saved_version = version;
  }
  save_in_progress_ = false;
  return ok_status();
}

void PhysicsWorld::abort_physics_save() { save_in_progress_ = false; }

PhysicsHeaderInfo PhysicsWorld::physics_header_info(std::uint64_t salt_check) const {
  PhysicsHeaderInfo info;
  info.salt_check = salt_check;
  info.step_index = step_index_;
  info.dt_seconds = config_.step_seconds;
  info.gravity_y = config_.gravity_y;
  info.body_id_high_water = body_id_high_water_;
  info.solver = solver_active_;
  return info;
}

Result<ShapeHandle> PhysicsWorld::register_shape_descriptor(
    const ShapeDescriptorEntry& entry) {
  if (Status status = require_running(); !status) return status.error();
  auto desc = parse_canonical_shape_bytes(entry.canonical_bytes);
  if (!desc) {
    return desc.error();
  }
  auto handle = shapes_.request_shape(desc.value());
  if (!handle) {
    return handle.error();
  }
  // Full-byte collision defense (design s.16): the registry's
  // resident canonical bytes for this hash must equal the
  // descriptor bytes exactly; a hash collision must never
  // silently substitute different geometry.
  auto resident = shapes_.canonical_bytes(handle.value());
  if (!resident) {
    return resident.error();
  }
  if (resident.value() != entry.canonical_bytes) {
    return make_error(ErrorCode::ParseError,
                      "shape descriptor hash collision: resident geometry "
                      "differs from descriptor bytes for the same content "
                      "hash");
  }
  retain_shape_bytes(entry.content_hash, entry.canonical_bytes);
  return handle.value();
}

Result<std::vector<std::uint8_t>> PhysicsWorld::descriptor_bytes_for_hash(
    const std::array<std::uint8_t, 32>& content_hash) const {
  if (auto it = retained_shape_bytes_.find(content_hash);
      it != retained_shape_bytes_.end()) {
    return it->second;
  }
  const ShapeHandle handle{content_hash, shapes_.cook_version()};
  if (auto bytes = shapes_.canonical_bytes(handle); bytes) {
    return bytes.value();
  }
  return make_error(ErrorCode::NotFound,
                    "canonical shape bytes are unavailable for a shape "
                    "referenced by saved physics state");
}

Status PhysicsWorld::install_loaded_chunk_state(PhysicsChunkState state) {
  if (Status status = require_running(); !status) return status;
  if (save_in_progress_) {
    return make_error(ErrorCode::Unavailable,
                      "cannot install loaded physics state during a save "
                      "transaction");
  }
  if (state.version < kPhysicsStateMinSupportedVersion ||
      state.version > kPhysicsStateVersion) {
    return make_error(ErrorCode::ParseError,
                      "unsupported physics chunk state version " +
                          std::to_string(state.version));
  }
  const world::ChunkCoord coord = state.coord;
  if (captured_.find(coord) != captured_.end()) {
    return make_error(ErrorCode::AlreadyExists,
                      "chunk already holds a retained captured physics state");
  }
  for (const auto& [id, record] : bodies_) {
    (void)id;
    if (world::chunk_of(record.desc.position) == coord) {
      return make_error(ErrorCode::AlreadyExists,
                        "chunk has live homed bodies; loaded state installs "
                        "into a fresh world only");
    }
  }
  std::unordered_set<BodyId, BodyIdHash> seen;
  for (const PhysicsBodyRecord& body : state.bodies) {
    if (!seen.insert(body.id).second || bodies_.find(body.id) != bodies_.end()) {
      return make_error(ErrorCode::AlreadyExists,
                        "loaded body id " + body.id.to_string() +
                            " is already registered");
    }
  }
  for (const PhysicsBodyRecord& body : state.bodies) {
    if (body_id_high_water_ < body.id) {
      body_id_high_water_ = body.id;
    }
  }
  ChunkSaveVersions& versions = save_versions_[coord];
  if (versions.physics_version == 0) {
    versions.physics_version = 1;
  }
  versions.saved_version = versions.physics_version;  // loaded = clean
  captured_.emplace(coord, std::move(state));
  return ok_status();
}

Status PhysicsWorld::apply_loaded_physics_configuration(
    const PhysicsHeaderInfo& info) {
  if (Status status = require_running(); !status) return status;
  if (!bodies_.empty() || !captured_.empty() || step_index_ != 0) {
    return make_error(ErrorCode::AlreadyExists,
                      "saved physics configuration applies to a fresh world "
                      "only");
  }
  if (Status status = validate_step_seconds(info.dt_seconds); !status) {
    return status;
  }
  if (!std::isfinite(info.gravity_y)) {
    return make_error(ErrorCode::ParseError,
                      "saved physics gravity is not finite");
  }
  if (Status status = validate_solver_settings(info.solver); !status) {
    return make_error(ErrorCode::ParseError,
                      "saved physics solver settings are invalid: " +
                          status.error().message);
  }
  config_.step_seconds = info.dt_seconds;
  config_.gravity_y = info.gravity_y;
  solver_active_ = info.solver;
  solver_pending_.reset();
  pending_step_.reset();
  step_index_ = info.step_index;
  body_id_high_water_ = info.body_id_high_water;
  body_id_high_water_loaded_ = true;
  return ok_status();
}

void PhysicsWorld::note_physics_saved(std::uint64_t bytes_written,
                                      std::uint64_t descriptor_bytes) {
  ++physics_saves_;
  physics_bytes_written_ += bytes_written;
  physics_descriptor_bytes_ = descriptor_bytes;
}

void PhysicsWorld::note_physics_loaded(std::uint64_t bytes_read,
                                       std::size_t chunks_dropped) {
  ++physics_loads_;
  physics_bytes_read_ += bytes_read;
  physics_chunks_dropped_ += chunks_dropped;
}

void PhysicsWorld::set_chunk_save_versions_for_test(world::ChunkCoord coord,
                                                    std::uint64_t physics_version,
                                                    std::uint64_t saved_version) {
  save_versions_[coord] = ChunkSaveVersions{physics_version, saved_version};
}

PhysicsStats PhysicsWorld::stats() const {
  PhysicsStats stats;
  stats.steps_executed = step_index_;
  stats.bodies_registered = bodies_.size();
  for (const auto& [id, record] : bodies_) {
    (void)id;
    if (regions_.find(world::chunk_of(record.desc.position)) != regions_.end()) {
      ++stats.bodies_active;
    }
  }
  stats.regions_active = regions_.size();
  for (const auto& [coord, region] : regions_) {
    (void)coord;
    if (!region.static_ready()) ++stats.regions_static_pending;
  }
  const ShapeRegistryStats shape_stats = shapes_.stats();
  stats.shapes_registered = shape_stats.entries;
  stats.shapes_ready = shape_stats.entries_ready;
  stats.shapes_cooking = shape_stats.entries_cooking;
  stats.shapes_failed = shape_stats.entries_failed;
  stats.shapes_cancelled = shape_stats.entries_cancelled;
  stats.shape_cache_entries = shape_stats.cache_entries;
  stats.shape_cooks_started = shape_stats.cooks_started;
  stats.shape_cooks_succeeded = shape_stats.cooks_succeeded;
  stats.shape_cooks_failed = shape_stats.cooks_failed;
  stats.shape_cooks_cancelled = shape_stats.cooks_cancelled;
  stats.shape_dedup_hits = shape_stats.dedup_hits;
  stats.shape_cache_hits = shape_stats.cache_hits;
  stats.shape_cooked_bytes = shape_stats.cooked_bytes;
  stats.events_pending = events_.size();
  stats.bodies_migrated = bodies_migrated_;
  stats.chunk_states_captured = chunk_states_captured_;
  stats.chunk_states_restored = chunk_states_restored_;
  stats.bodies_unloaded_destroyed = bodies_unloaded_destroyed_;
  stats.region_unload_blocks = region_unload_blocks_;
  stats.region_capture_failures = region_capture_failures_;
  stats.region_restore_failures = region_restore_failures_;
  stats.region_static_failures = region_static_failures_;
  stats.regions_present = regions_.size();
  for (const auto& [coord, region] : regions_) {
    (void)coord;
    if (region.state() == RegionState::Quiescent) ++stats.regions_quiescent;
    if (region.static_ready()) ++stats.regions_collidable;
  }
  stats.region_budget_deferrals = region_budget_deferrals_;
  stats.body_budget_rejections = body_budget_rejections_;
  stats.region_quiescent_entries = region_quiescent_entries_;
  stats.region_quiescent_wakes = region_quiescent_wakes_;
  stats.region_y_rebases = region_y_rebases_;
  stats.region_last_sync_ms = region_last_sync_ms_;
  stats.region_budget_max_active = region_budget_.max_active_regions;
  stats.region_budget_max_bodies_total = region_budget_.max_bodies_total;
  stats.region_budget_max_bodies_per_region =
      region_budget_.max_bodies_per_region;
  // WF-M5-008 P2 persistence observability.
  stats.physics_saves = physics_saves_;
  stats.physics_loads = physics_loads_;
  stats.physics_bytes_written = physics_bytes_written_;
  stats.physics_bytes_read = physics_bytes_read_;
  stats.physics_dirty_chunks = physics_dirty_chunks().size();
  stats.captured_store_entries = captured_.size();
  for (const auto& [coord, state] : captured_) {
    (void)coord;
    stats.captured_store_bodies += state.bodies.size();
  }
  stats.physics_chunks_dropped = physics_chunks_dropped_;
  stats.physics_descriptor_bytes = physics_descriptor_bytes_;
  for (const auto& [coord, runtime] : region_runtime_) {
    (void)coord;
    if (runtime.terrain_registered) ++stats.terrain_bodies_active;
  }
  for (const auto& [id, record] : bodies_) {
    (void)id;
    if (regions_overlapped_by(record.desc.position, record.desc.collider_half_extents)
            .size() > 1) {
      ++stats.bodies_multi_region;
    }
  }
  stats.step_changes_applied = step_changes_applied_;
  stats.solver_settings_changes = solver_settings_changes_;
  const BroadphaseMetrics broadphase = broadphase_.metrics();
  stats.broadphase_generation = broadphase.generation;
  stats.broadphase_pairs_raw = broadphase.candidate_pairs_raw;
  stats.broadphase_pairs_eligible = broadphase.candidate_pairs_eligible;
  stats.broadphase_pairs_emitted = broadphase.candidate_pairs;
  stats.broadphase_false_positives = broadphase.false_positive_pairs;
  stats.broadphase_peak_pairs = broadphase.peak_candidate_pairs;
  stats.broadphase_capacity_failures = broadphase.capacity_exceeded_count;
  stats.broadphase_generation_failures = broadphase.generation_failures;
  stats.broadphase_regions = broadphase.region_count;
  stats.broadphase_memory_bytes = broadphase.memory_bytes;
  stats.broadphase_build_ms = broadphase.build_ms;
  stats.broadphase_update_ms = broadphase.update_ms;
  stats.broadphase_generate_ms = broadphase.generate_ms;
  stats.broadphase_query_ms = broadphase.query_ms;
  stats.broadphase_query_count = broadphase.query_count;
  stats.broadphase_workers = broadphase.worker_count;
  {
    std::lock_guard<std::mutex> lock(extents_cache_mutex_);
    stats.extents_cache_size = extents_cache_.size();
    stats.extents_cache_hits = extents_cache_hits_;
    stats.extents_cache_misses = extents_cache_misses_;
    stats.extents_cache_evictions = extents_cache_evictions_;
  }
  stats.narrowphase_generation = narrowphase_metrics_.generation_id;
  stats.narrowphase_pairs = narrowphase_metrics_.pairs_considered;
  stats.narrowphase_contacts = narrowphase_metrics_.pairs_contact;
  stats.narrowphase_no_contacts = narrowphase_metrics_.pairs_no_contact;
  stats.narrowphase_filtered = narrowphase_metrics_.pairs_filtered;
  stats.narrowphase_failures = narrowphase_metrics_.failures_invalid_input +
                               narrowphase_metrics_.failures_stale_generation +
                               narrowphase_metrics_.failures_capacity +
                               narrowphase_metrics_.failures_allocation +
                               narrowphase_metrics_.failures_narrowphase +
                               narrowphase_metrics_.failures_contact_generation;
  stats.narrowphase_generation_failures = narrowphase_metrics_.generation_failures;
  stats.narrowphase_ms = narrowphase_metrics_.generate_ms;
  {
    std::lock_guard<std::mutex> lock(contacts_mutex_);
    stats.contact_manifolds = contacts_->size();
    for (const ContactManifold& manifold : *contacts_) {
      stats.contact_points += manifold.points.size();
    }
    stats.contacts_invalidated = invalidations_total_;
    stats.manifolds_invalidated = manifolds_invalidated_;
  }
  if (dynamics_) {
    const SolverMetrics& m = dynamics_->metrics;
    stats.solver_velocity_ms = m.solver_velocity_ms;
    stats.solver_position_ms = m.solver_position_ms;
    stats.manifold_build_ms = m.manifold_build_ms;
    stats.integration_ms = m.integration_ms;
    stats.solver_islands = m.islands;
    stats.bodies_sleeping = m.bodies_sleeping;
    stats.dormant_points_skipped = m.dormant_points_skipped;
    stats.solver_velocity_clamps = dynamics_->velocity_clamps;
    stats.solver_wakes = dynamics_->wakes;
    stats.solver_sleeps = dynamics_->sleeps;
    stats.teleport_commits_applied = dynamics_->teleport_commits_applied;
    stats.teleport_commits_dropped = dynamics_->teleport_commits_dropped;
  }
  stats.characters_attached = characters_.size();
  stats.character_contacts = character_contacts_total_;
  stats.character_pushes = character_pushes_total_;
  stats.character_query_failures = character_query_failures_total_;
  stats.character_depenetration_failures =
      character_depenetration_failures_total_;
  stats.character_teleports = character_teleports_total_;
  stats.character_phase_ms = character_phase_ms_;
  return stats;
}

// --- Physics Observatory (WF-M5-009 P1) --------------------------------------
// Read-only aggregation at the step boundary: the record is built
// exclusively from already-published stage metrics and O(1)/O(regions)
// counters. No physics state is written, no extra collision or
// solve work runs, and recording allocates nothing.

void PhysicsWorld::record_observatory_step() {
  if (!observatory_.enabled()) return;
  const SolverMetrics solver = solver_metrics();
  const BroadphaseMetrics broad = broadphase_metrics();
  const NarrowphaseMetrics narrow = narrowphase_metrics();

  const auto delta = [](std::uint64_t current, std::uint64_t previous) {
    return current >= previous ? current - previous : 0;
  };

  PhysicsStepRecord record;
  record.step_index = step_index_;
  record.stage_ms[static_cast<std::size_t>(PhysicsStage::Broadphase)] = solver.broadphase_ms;
  record.stage_ms[static_cast<std::size_t>(PhysicsStage::Narrowphase)] = solver.narrowphase_ms;
  record.stage_ms[static_cast<std::size_t>(PhysicsStage::ManifoldBuild)] =
      solver.manifold_build_ms;
  record.stage_ms[static_cast<std::size_t>(PhysicsStage::VelocitySolve)] =
      solver.solver_velocity_ms;
  record.stage_ms[static_cast<std::size_t>(PhysicsStage::PositionSolve)] =
      solver.solver_position_ms;
  record.stage_ms[static_cast<std::size_t>(PhysicsStage::Integration)] = solver.integration_ms;
  // Region-sync time is the most recent sync preceding this step
  // (sync runs at the boundary before stepping).
  record.stage_ms[static_cast<std::size_t>(PhysicsStage::RegionSync)] = region_last_sync_ms_;
  record.stage_ms[static_cast<std::size_t>(PhysicsStage::Character)] = character_phase_ms_;
  record.stage_ms[static_cast<std::size_t>(PhysicsStage::StepTotal)] = solver.step_total_ms;

  record.bodies_total = static_cast<std::uint32_t>(bodies_.size());
  record.bodies_awake = static_cast<std::uint32_t>(solver.bodies_awake);
  record.bodies_sleeping = static_cast<std::uint32_t>(solver.bodies_sleeping);
  record.bodies_kinematic =
      static_cast<std::uint32_t>(bodies_by_type_[static_cast<std::size_t>(BodyType::Kinematic)]);
  record.bodies_static =
      static_cast<std::uint32_t>(bodies_by_type_[static_cast<std::size_t>(BodyType::Static)]);

  record.islands = static_cast<std::uint32_t>(solver.islands);
  record.largest_island = static_cast<std::uint32_t>(solver.largest_island);
  record.sleeping_islands = static_cast<std::uint32_t>(solver.sleeping_islands);
  for (std::size_t i = 0; i < 5; ++i) {
    record.island_histogram[i] = static_cast<std::uint32_t>(solver.island_histogram[i]);
  }

  record.candidate_pairs_raw = broad.candidate_pairs_raw;
  record.candidate_pairs_eligible = broad.candidate_pairs_eligible;
  record.candidate_pairs_emitted = broad.candidate_pairs;
  record.false_positive_pairs = broad.false_positive_pairs;
  record.manifolds = narrow.manifolds_published;
  record.contact_points = narrow.points_published;
  record.constraints = solver.constraints;
  record.points_solved = solver.points_solved;
  record.dormant_points_skipped = solver.dormant_points_skipped;
  record.duplicate_points_skipped = solver.duplicate_points_skipped;
  record.warm_start_hits = delta(solver.warm_start_hits, observatory_prev_.warm_hits);
  record.warm_start_misses = delta(solver.warm_start_misses, observatory_prev_.warm_misses);

  record.velocity_iterations_used = solver.velocity_iterations_used;
  record.position_iterations_used = solver.position_iterations_used;
  record.substeps_used = solver.substeps_used;

  record.velocity_clamps = delta(solver.velocity_clamps, observatory_prev_.velocity_clamps);
  record.ccd_clamps = delta(solver.ccd_substep_clamps, observatory_prev_.ccd_clamps);
  // No quarantine path exists in the 005 solver (non-finite state
  // is rejected at registration/validation); the counter is
  // honestly zero until a quarantine mechanism lands.
  record.quarantine_events = 0;
  record.depenetration_failures = delta(character_depenetration_failures_total_,
                                        observatory_prev_.character_depenetration);
  record.suspended_constraints =
      narrow.failures_capacity + narrow.capacity_manifolds_reached;
  record.surface_fallbacks = delta(solver.surface_fallbacks, observatory_prev_.surface_fallbacks);
  record.surface_invalid =
      delta(solver.surface_invalid_samples, observatory_prev_.surface_invalid);
  record.surface_stale = delta(solver.surface_stale_samples, observatory_prev_.surface_stale);
  record.broadphase_capacity_events =
      delta(broad.capacity_exceeded_count, observatory_prev_.broadphase_capacity);
  record.narrowphase_capacity_events = narrow.failures_capacity;
  record.wakes = delta(solver.wakes, observatory_prev_.wakes);
  record.sleeps = delta(solver.sleeps, observatory_prev_.sleeps);

  record.regions_present = static_cast<std::uint32_t>(regions_.size());
  for (const auto& [coord, region] : regions_) {
    (void)coord;
    switch (region.state()) {
      case RegionState::Active: ++record.regions_active; break;
      case RegionState::StaticPending: ++record.regions_static_pending; break;
      case RegionState::Quiescent: ++record.regions_quiescent; break;
      case RegionState::Unloading: break;
    }
  }
  record.regions_deferred = static_cast<std::uint32_t>(region_deferral_since_step_.size());

  observatory_prev_.velocity_clamps = solver.velocity_clamps;
  observatory_prev_.ccd_clamps = solver.ccd_substep_clamps;
  observatory_prev_.wakes = solver.wakes;
  observatory_prev_.sleeps = solver.sleeps;
  observatory_prev_.surface_fallbacks = solver.surface_fallbacks;
  observatory_prev_.surface_invalid = solver.surface_invalid_samples;
  observatory_prev_.surface_stale = solver.surface_stale_samples;
  observatory_prev_.warm_hits = solver.warm_start_hits;
  observatory_prev_.warm_misses = solver.warm_start_misses;
  observatory_prev_.broadphase_capacity = broad.capacity_exceeded_count;
  observatory_prev_.character_depenetration = character_depenetration_failures_total_;

  observatory_.record_step(record);
}

void PhysicsWorld::publish_observatory_reports() const {
  const int next = published_slot_ ^ 1;
  compute_memory_report(published_memory_[next]);
  compute_region_report(published_regions_[next]);
  compute_region_splits(published_splits_[next]);
  std::lock_guard<std::mutex> lock(accounting_mutex_);
  published_slot_ = next;
  published_valid_ = true;
}

MemoryReport PhysicsWorld::observatory_memory_report() const {
  std::lock_guard<std::mutex> lock(accounting_mutex_);
  if (!accounting_stepping_) {
    // Between steps: refresh the whole published bundle so
    // the three reports always describe the same state.
    const int next = published_slot_ ^ 1;
    compute_memory_report(published_memory_[next]);
    compute_region_report(published_regions_[next]);
    compute_region_splits(published_splits_[next]);
    published_slot_ = next;
    published_valid_ = true;
  }
  return published_memory_[published_slot_];
}

RegionObservability PhysicsWorld::observatory_region_report() const {
  std::lock_guard<std::mutex> lock(accounting_mutex_);
  if (!accounting_stepping_) {
    const int next = published_slot_ ^ 1;
    compute_memory_report(published_memory_[next]);
    compute_region_report(published_regions_[next]);
    compute_region_splits(published_splits_[next]);
    published_slot_ = next;
    published_valid_ = true;
  }
  return published_regions_[published_slot_];
}

void PhysicsWorld::compute_region_splits(std::vector<RegionSplit>& splits) const {
  splits.clear();
  if (observatory_.level() != ObservatoryLevel::Full) return;
  for (const auto& [coord, region] : regions_) {
    RegionSplit split;
    split.coord = coord;
    split.state = static_cast<int>(region.state());
    splits.push_back(split);
  }
  // Homed/awake counts with region_info()'s definitions
  // (homed = chunk_of(position) == coord; awake = homed
  // Dynamic and not sleeping), computed without the
  // allocating RegionInfo path.
  for (const auto& [id, record] : bodies_) {
    (void)id;
    const world::ChunkCoord home = world::chunk_of(record.desc.position);
    for (RegionSplit& split : splits) {
      if (split.coord == home) {
        ++split.bodies_homed;
        if (record.desc.type == BodyType::Dynamic && !record.desc.sleeping) {
          ++split.bodies_awake;
        }
        break;
      }
    }
  }
  for (RegionSplit& split : splits) {
    split.bodies_sleeping = split.bodies_homed >= split.bodies_awake
                                ? split.bodies_homed - split.bodies_awake
                                : 0;
  }
}

void PhysicsWorld::compute_memory_report(MemoryReport& report) const {
  report = MemoryReport{};
  const auto set_category = [&](MemoryCategory category, std::uint64_t in_use,
                                std::uint64_t evictable, bool exact) {
    MemoryCategoryBytes& slot = report.categories[static_cast<std::size_t>(category)];
    slot.in_use = in_use;
    slot.evictable = evictable;
    slot.exact = exact;
  };
  // Node-accounting conventions (known allocations): unordered_map
  // node = value pair + next pointer + cached hash; std::map node
  // = value pair + three tree pointers. Bucket arrays are counted
  // at capacity. Allocator metadata stays excluded (disclosed).
  const std::uint64_t body_node_bytes =
      sizeof(std::pair<const BodyId, BodyRecord>) + sizeof(void*) + sizeof(std::size_t);
  report.body_count = bodies_.size();
  report.body_record_bytes = body_node_bytes;
  report.body_bucket_bytes = bodies_.bucket_count() * sizeof(void*);
  set_category(MemoryCategory::Bodies,
               report.body_count * body_node_bytes + report.body_bucket_bytes, 0, true);

  set_category(MemoryCategory::Broadphase, broadphase_metrics().memory_bytes, 0, true);

  // Published contacts are swapped under contacts_mutex_ by
  // publish_contacts(); hold a shared_ptr copy so the vector
  // outlives a concurrent republication.
  std::shared_ptr<const std::vector<ContactManifold>> contacts;
  std::size_t contact_index_size = 0;
  {
    std::lock_guard<std::mutex> lock(contacts_mutex_);
    contacts = contacts_;
    contact_index_size = contact_index_.size();
  }
  std::uint64_t point_capacity = 0;
  if (contacts) {
    for (const ContactManifold& manifold : *contacts) {
      point_capacity += manifold.points.capacity();
    }
  }
  report.manifold_count = contacts ? contacts->size() : 0;
  report.manifold_point_capacity = point_capacity;
  report.manifold_record_bytes = sizeof(ContactManifold);
  report.point_record_bytes = sizeof(ContactPoint);
  report.contact_index_bytes =
      contact_index_size *
      (sizeof(std::pair<const BroadphasePair, std::size_t>) + 3 * sizeof(void*));
  set_category(MemoryCategory::Manifolds,
               (contacts ? contacts->capacity() : 0) * sizeof(ContactManifold) +
                   point_capacity * sizeof(ContactPoint) + report.contact_index_bytes,
               0, true);

  std::uint64_t warm_bytes = 0;
  if (dynamics_) {
    report.warm_entries = dynamics_->warm_cache.size();
    report.warm_entry_bytes = sizeof(std::pair<std::uint64_t, detail::CachedImpulse>);
    report.persistent_points = dynamics_->persistent_points.size();
    report.persistent_point_bytes = sizeof(detail::PersistentPoint);
    warm_bytes = dynamics_->warm_cache.capacity() * report.warm_entry_bytes +
                 dynamics_->persistent_points.capacity() * report.persistent_point_bytes;
  }
  set_category(MemoryCategory::WarmCache, warm_bytes, 0, true);

  // Registry accounting is a pure function of registry
  // state; reuse the cached value while its generation is
  // unchanged (step-end publish runs every step).
  const std::uint64_t shapes_generation = shapes_.accounting_generation();
  if (shapes_generation != cached_shapes_generation_) {
    shapes_.memory_accounting_into(cached_shapes_accounting_);
    cached_shapes_generation_ = shapes_generation;
  }
  const ShapeMemoryAccounting& shapes = cached_shapes_accounting_;
  std::uint64_t retained_source_bytes = 0;
  for (const auto& [hash, bytes] : retained_shape_bytes_) {
    (void)hash;
    retained_source_bytes += bytes.capacity();
  }
  retained_source_bytes +=
      retained_shape_bytes_.size() *
      (sizeof(std::pair<const std::array<std::uint8_t, 32>, std::vector<std::uint8_t>>) +
       3 * sizeof(void*));
  set_category(MemoryCategory::ShapeSources, shapes.source_bytes_in_use + retained_source_bytes,
               shapes.source_bytes_evictable, true);
  set_category(MemoryCategory::CookedGeometry, shapes.cooked_bytes_in_use, 0, true);
  set_category(MemoryCategory::Bvh, shapes.bvh_bytes_in_use, 0, true);
  set_category(MemoryCategory::ShapeCache, 0, shapes.cache_bytes_evictable, true);

  std::uint64_t region_bytes =
      regions_.size() * (sizeof(PhysicsRegion) + sizeof(RegionRuntime));
  for (const auto& [coord, handles] : region_static_shapes_) {
    (void)coord;
    region_bytes += handles.capacity() * sizeof(ShapeHandle);
  }
  for (const auto& [coord, state] : captured_) {
    (void)coord;
    region_bytes += state.bodies.capacity() * sizeof(PhysicsBodyRecord);
    region_bytes += state.warm_entries.capacity() * sizeof(WarmStartEntry);
    region_bytes += state.persistent_points.capacity() * sizeof(PersistentPointRecord);
  }
  region_bytes += captured_.size() *
                  (sizeof(std::pair<const world::ChunkCoord, PhysicsChunkState>) +
                   3 * sizeof(void*));
  set_category(MemoryCategory::RegionRuntime, region_bytes, 0, true);

  set_category(MemoryCategory::Observatory, observatory_.memory_bytes(), 0, true);
  set_category(MemoryCategory::Unclassified, 0, 0, false);

  for (const MemoryCategoryBytes& category : report.categories) {
    report.total_in_use += category.in_use;
    report.total_evictable += category.evictable;
    if (category.exact) {
      report.accounted_exact_total += category.in_use + category.evictable;
    }
  }
}

void PhysicsWorld::compute_region_report(RegionObservability& report) const {
  report = RegionObservability{};
  report.regions_present = regions_.size();
  for (const auto& [coord, region] : regions_) {
    (void)coord;
    switch (region.state()) {
      case RegionState::Active: ++report.regions_active; break;
      case RegionState::StaticPending: ++report.regions_static_pending; break;
      case RegionState::Quiescent: ++report.regions_quiescent; break;
      case RegionState::Unloading: break;
    }
  }
  report.regions_deferred_now = region_deferral_since_step_.size();
  report.activations_total = region_activations_total_;
  report.deferrals_total = region_budget_deferrals_;
  report.unload_blocked_total = region_unload_blocks_;
  report.captures_total = chunk_states_captured_;
  report.restores_total = chunk_states_restored_;
  const double step_ms = config_.step_seconds * 1000.0;
  for (const auto& [coord, since] : region_deferral_since_step_) {
    (void)coord;
    report.longest_current_deferral_ms = std::max(
        report.longest_current_deferral_ms, static_cast<double>(step_index_ - since) * step_ms);
  }
  observatory_.fill_activation_stats(report);
}

Result<PhysicsSnapshot> PhysicsWorld::observatory_snapshot() const {
  if (Status status = require_running(); !status) return status.error();
  std::vector<RegionSplit> splits;
  {
    std::lock_guard<std::mutex> lock(accounting_mutex_);
    if (!accounting_stepping_) {
      const int next = published_slot_ ^ 1;
      compute_memory_report(published_memory_[next]);
      compute_region_report(published_regions_[next]);
      compute_region_splits(published_splits_[next]);
      published_slot_ = next;
      published_valid_ = true;
    }
    splits = published_splits_[published_slot_];
  }
  return observatory_.snapshot(observatory_memory_report(), shapes_.cook_observability(),
                               observatory_region_report(), std::move(splits));
}

std::string PhysicsWorld::physics_config_hash() const {
  std::string canonical;
  const auto append_double = [&](double value) {
    std::uint64_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    canonical += std::to_string(bits);
    canonical += ';';
  };
  const auto append_float = [&](float value) {
    std::uint32_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    canonical += std::to_string(bits);
    canonical += ';';
  };
  append_double(config_.step_seconds);
  append_double(config_.gravity_y);
  append_double(config_.border_margin_m);
  const SolverSettings& solver = solver_active_;
  append_float(solver.contact_slop_m);
  append_float(solver.position_correction_beta);
  canonical += std::to_string(solver.velocity_iterations) + ';';
  canonical += std::to_string(solver.position_iterations) + ';';
  append_float(solver.sleep_linear_speed_mps);
  append_float(solver.sleep_angular_speed_radps);
  append_double(solver.sleep_delay_seconds);
  append_float(solver.restitution_threshold_mps);
  append_float(solver.max_linear_speed_mps);
  append_float(solver.max_angular_speed_radps);
  canonical += std::to_string(solver.max_ccd_substeps) + ';';
  append_float(solver.linear_damping);
  append_float(solver.angular_damping);
  append_float(solver.max_position_correction_m);
  append_float(solver.wake_impulse_threshold_ns);
  canonical += solver.enable_warm_starting ? "1;" : "0;";
  canonical += solver.enable_sleeping ? "1;" : "0;";
  canonical += std::to_string(static_cast<int>(observatory_.level())) + ';';
  return sha256(canonical.data(), canonical.size()).hex();
}

DiagnosticMetadata PhysicsWorld::observatory_metadata(const std::string& benchmark_id) const {
  DiagnosticMetadata metadata;
  metadata.schema_version = 1;
  metadata.build_id = physics_build_id();
  metadata.physics_config_hash = physics_config_hash();
  metadata.benchmark_id = benchmark_id;
  metadata.level = observatory_.level();
  const std::vector<PhysicsStepRecord> window = observatory_.window_records();
  metadata.step_begin = window.empty() ? step_index_ : window.front().step_index;
  metadata.step_end = window.empty() ? step_index_ : window.back().step_index;
  return metadata;
}

}  // namespace wf::physics
