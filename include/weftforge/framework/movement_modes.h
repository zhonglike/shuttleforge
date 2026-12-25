#pragma once

// Shuttleforge movement modes data layer (2026-12-25):
// swimming / climbing / gliding, clean-room generic game
// mechanics on top of the existing heightfield character
// controller (physics/terrain_collision.h) and shallow
// water queries (world/shallow_water.h WadingSample /
// BuoyancySample). This layer owns mode state, stamina /
// oxygen bookkeeping and deterministic fixed-step motion
// math; it does not own animation, rendering, input
// devices or scene collision. Feel is NOT_VERIFIED: no
// human has swum, climbed or glided with these numbers.
//
// Conventions: positions are feet points in metres, y up,
// dt in seconds, stamina/oxygen are 0..100 pools. Every
// step validates dt and inputs and reports named errors
// instead of silently clamping garbage into motion.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include "weftforge/core/math.h"
#include "weftforge/world/shallow_water.h"

namespace wf::movement {

enum class MoveError : std::uint8_t {
  None,
  InvalidDt,
  InvalidParams,
  InvalidInput,
  NotAirborne,       // glide deploy while grounded
  TooLow,            // glide deploy below min height/speed
  NoStamina,         // deploy/attach with empty pool
  SurfaceNotClimbable,
  BadFacing,         // not facing the climb surface
  NotAttached,
  AlreadyDeployed,
};

inline const char* to_string(MoveError e) {
  switch (e) {
    case MoveError::None: return "None";
    case MoveError::InvalidDt: return "InvalidDt";
    case MoveError::InvalidParams: return "InvalidParams";
    case MoveError::InvalidInput: return "InvalidInput";
    case MoveError::NotAirborne: return "NotAirborne";
    case MoveError::TooLow: return "TooLow";
    case MoveError::NoStamina: return "NoStamina";
    case MoveError::SurfaceNotClimbable:
      return "SurfaceNotClimbable";
    case MoveError::BadFacing: return "BadFacing";
    case MoveError::NotAttached: return "NotAttached";
    case MoveError::AlreadyDeployed: return "AlreadyDeployed";
  }
  return "?";
}

namespace detail {
inline bool finite(float v) { return std::isfinite(v); }
inline bool finite3(Vec3 v) {
  return finite(v.x) && finite(v.y) && finite(v.z);
}
inline float clampf(float v, float lo, float hi) {
  return std::clamp(v, lo, hi);
}
// Exponential approach factor, frame-rate independent.
inline float approach(float rate_per_s, float dt) {
  return 1.0f - std::exp(-rate_per_s * dt);
}
}  // namespace detail

// ---- Swimming ---------------------------------------------------------

enum class SwimMode : std::uint8_t {
  Dry,       // depth below wading threshold
  Wading,    // feet on bed, water below chest
  Swimming,  // buoyant, head normally above surface
  Diving,    // head submerged (by input or momentum)
};

enum class Stroke : std::uint8_t {
  Tread,       // stay afloat, slow drift
  Breaststroke,
  Freestyle,   // fast, expensive
};

enum class SwimEvent : std::uint8_t {
  EnteredWater,     // Dry -> Wading
  StartedSwimming,  // Wading -> Swimming
  StoppedSwimming,  // Swimming -> Wading (hysteresis)
  HeadSubmerged,
  HeadSurfaced,
  OxygenEmpty,        // first tick at zero oxygen
  SuffocationDamage,  // periodic while oxygen is zero
  StaminaEmpty,       // forced tread until recovered
  TouchedBed,
};

struct SwimParams {
  float body_height_m = 1.8f;
  // Mean body density / water density. Equilibrium
  // submerged fraction equals this ratio (matches
  // shallow_water buoyancy_accel = frac*g/ratio), so
  // 0.92 floats with ~14cm of head above the surface.
  float density_ratio = 0.92f;
  float wade_depth_m = 0.25f;    // Dry -> Wading
  float swim_depth_m = 1.15f;    // Wading -> Swimming
  float exit_depth_m = 0.95f;    // Swimming -> Wading (< swim)
  float gravity = 9.81f;
  float vertical_drag = 2.2f;    // 1/s on vy in water
  float tread_speed_ms = 0.35f;
  float breast_speed_ms = 1.1f;
  float freestyle_speed_ms = 2.2f;
  float tread_drain = 1.0f;      // stamina / s
  float breast_drain = 2.5f;
  float freestyle_drain = 6.0f;
  float stamina_regen = 8.0f;    // /s while Dry/Wading/tread-low
  float oxygen_seconds = 45.0f;  // full pool underwater
  float oxygen_refill = 30.0f;   // pool points / s at surface
  float suffocation_damage = 5.0f;  // per event, 1 event/s
  float dive_speed_ms = 1.2f;    // commanded vertical speed

  bool valid() const {
    return body_height_m > 0.5f && density_ratio > 0.3f &&
           density_ratio < 1.5f && wade_depth_m >= 0.0f &&
           swim_depth_m > wade_depth_m &&
           exit_depth_m < swim_depth_m &&
           exit_depth_m > wade_depth_m && gravity > 0.0f &&
           oxygen_seconds > 0.0f && tread_speed_ms >= 0.0f &&
           breast_speed_ms >= tread_speed_ms &&
           freestyle_speed_ms >= breast_speed_ms;
  }
  float stroke_speed(Stroke s) const {
    switch (s) {
      case Stroke::Tread: return tread_speed_ms;
      case Stroke::Breaststroke: return breast_speed_ms;
      case Stroke::Freestyle: return freestyle_speed_ms;
    }
    return 0.0f;
  }
  float stroke_drain(Stroke s) const {
    switch (s) {
      case Stroke::Tread: return tread_drain;
      case Stroke::Breaststroke: return breast_drain;
      case Stroke::Freestyle: return freestyle_drain;
    }
    return 0.0f;
  }
};

struct SwimEnvironment {
  float water_surface_y = 0.0f;
  float bed_y = -10.0f;          // ground under the swimmer
  Vec3 flow_velocity{};          // current, m/s (shallow water)
  bool has_water = true;         // false = dry land sample
};

struct SwimInput {
  Vec3 move_dir{};        // xz wish direction, magnitude <= 1
  Stroke stroke = Stroke::Breaststroke;
  float dive = 0.0f;      // -1 rise .. +1 dive (swimming only)
};

struct SwimState {
  Vec3 position{};        // feet
  Vec3 velocity{};
  SwimMode mode = SwimMode::Dry;
  float stamina = 100.0f;
  float oxygen = 100.0f;
  bool head_submerged = false;
  float suffocation_timer = 0.0f;
  bool oxygen_empty_reported = false;
  bool stamina_empty_reported = false;
};

class Swimmer {
 public:
  explicit Swimmer(SwimParams params = {}) : params_(params) {}
  const SwimParams& params() const { return params_; }
  const SwimState& state() const { return state_; }
  SwimState& mutable_state() { return state_; }

  // Depth of water over the bed at the swimmer, metres.
  static float water_depth(const SwimEnvironment& env) {
    if (!env.has_water) return 0.0f;
    return std::max(0.0f, env.water_surface_y - env.bed_y);
  }
  // Submerged fraction of the body for a feet position.
  float submerged_fraction(const SwimEnvironment& env) const {
    if (!env.has_water) return 0.0f;
    const float submerged_m =
        env.water_surface_y - state_.position.y;
    return detail::clampf(submerged_m / params_.body_height_m,
                          0.0f, 1.0f);
  }
  // Feet y where buoyancy balances gravity at the surface.
  float equilibrium_feet_y(const SwimEnvironment& env) const {
    return env.water_surface_y -
           params_.density_ratio * params_.body_height_m;
  }

  // Shore climb-out judgement (data only; the caller moves
  // the character). Ledge is measured above water surface.
  enum class ShoreExit : std::uint8_t {
    Ok,
    LedgeTooHigh,
    GapTooWide,
    TooExhausted,
  };
  ShoreExit can_exit_to_shore(float ledge_above_water_m,
                              float horizontal_gap_m) const {
    if (ledge_above_water_m > 0.9f) return ShoreExit::LedgeTooHigh;
    if (horizontal_gap_m > 0.8f) return ShoreExit::GapTooWide;
    if (state_.stamina < 5.0f) return ShoreExit::TooExhausted;
    return ShoreExit::Ok;
  }

  MoveError step(float dt, const SwimInput& input,
                 const SwimEnvironment& env,
                 std::vector<SwimEvent>* events = nullptr) {
    if (!params_.valid()) return MoveError::InvalidParams;
    if (!(dt > 0.0f) || dt > 1.0f || !detail::finite(dt))
      return MoveError::InvalidDt;
    if (!detail::finite3(input.move_dir) ||
        !detail::finite(input.dive) || input.dive < -1.0f ||
        input.dive > 1.0f || !detail::finite3(env.flow_velocity))
      return MoveError::InvalidInput;
    auto emit = [&](SwimEvent e) {
      if (events) events->push_back(e);
    };

    const float depth = water_depth(env);
    const SwimMode before = state_.mode;
    // Mode transitions with hysteresis on the swim band.
    if (depth < params_.wade_depth_m) {
      state_.mode = SwimMode::Dry;
    } else if (before == SwimMode::Swimming ||
               before == SwimMode::Diving) {
      if (depth < params_.exit_depth_m)
        state_.mode = SwimMode::Wading;
    } else if (depth >= params_.swim_depth_m) {
      state_.mode = SwimMode::Swimming;
    } else {
      state_.mode = SwimMode::Wading;
    }
    if (before == SwimMode::Dry && state_.mode == SwimMode::Wading)
      emit(SwimEvent::EnteredWater);
    if ((before == SwimMode::Wading || before == SwimMode::Dry) &&
        state_.mode == SwimMode::Swimming)
      emit(SwimEvent::StartedSwimming);
    if ((before == SwimMode::Swimming ||
         before == SwimMode::Diving) &&
        state_.mode == SwimMode::Wading)
      emit(SwimEvent::StoppedSwimming);

    const bool buoyant = state_.mode == SwimMode::Swimming ||
                         state_.mode == SwimMode::Diving;
    Vec3 wish{input.move_dir.x, 0.0f, input.move_dir.z};
    const float wish_mag = wish.length();
    if (wish_mag > 1.0f) wish = wish * (1.0f / wish_mag);

    if (buoyant) {
      // Exhausted swimmers are forced to tread until the
      // pool recovers past the latch threshold (20), so
      // they cannot oscillate back into freestyle on the
      // first regenerated point.
      Stroke stroke = input.stroke;
      const bool exhausted = state_.stamina_empty_reported ||
                             state_.stamina <= 0.0f;
      if (exhausted) stroke = Stroke::Tread;
      if (exhausted && !state_.stamina_empty_reported) {
        state_.stamina_empty_reported = true;
        emit(SwimEvent::StaminaEmpty);
      }
      const float target_speed =
          params_.stroke_speed(stroke) *
          std::min(1.0f, wish_mag > 0.0f ? wish_mag : 0.0f);
      Vec3 target_vel = wish.normalized() * target_speed +
                        env.flow_velocity;
      target_vel.y = 0.0f;
      const float k = detail::approach(1.8f, dt);
      state_.velocity.x += (target_vel.x - state_.velocity.x) * k;
      state_.velocity.z += (target_vel.z - state_.velocity.z) * k;

      // Vertical: buoyancy vs gravity (same model as
      // shallow_water::buoyancy_at) + drag + dive command.
      const float frac = submerged_fraction(env);
      float accel_y = params_.gravity *
                          (frac / params_.density_ratio - 1.0f) -
                      params_.vertical_drag * state_.velocity.y;
      if (input.dive != 0.0f) {
        // Commanded vertical velocity overrides drift toward
        // equilibrium; still bounded by dive_speed.
        const float target_vy = -input.dive * params_.dive_speed_ms;
        accel_y += (target_vy - state_.velocity.y) * 4.0f;
      }
      state_.velocity.y += accel_y * dt;
      state_.position = state_.position + state_.velocity * dt;
      if (state_.position.y < env.bed_y) {
        state_.position.y = env.bed_y;
        if (state_.velocity.y < 0.0f) state_.velocity.y = 0.0f;
        emit(SwimEvent::TouchedBed);
      }

      // Stamina: stroke drain; while exhausted, treading
      // slowly recovers the pool so the swimmer is not
      // soft-locked, and the latch clears past 20.
      float drain = params_.stroke_drain(stroke) *
                    (wish_mag > 0.05f ? 1.0f : 0.4f);
      if (exhausted) drain = -params_.stamina_regen * 0.25f;
      state_.stamina =
          detail::clampf(state_.stamina - drain * dt, 0.0f, 100.0f);
      if (state_.stamina > 20.0f)
        state_.stamina_empty_reported = false;
    } else {
      // Dry/Wading: ground locomotion belongs to the
      // character controller; here we only recover pools
      // and let current push a wading character slightly.
      state_.stamina = detail::clampf(
          state_.stamina + params_.stamina_regen * dt, 0.0f, 100.0f);
      if (state_.mode == SwimMode::Wading) {
        const float push = detail::clampf(depth / 1.2f, 0.0f, 1.0f);
        state_.position.x += env.flow_velocity.x * push * dt;
        state_.position.z += env.flow_velocity.z * push * dt;
      }
      state_.velocity = {};
    }

    // Head submersion drives oxygen regardless of mode.
    const float head_y = state_.position.y + params_.body_height_m;
    const bool submerged =
        env.has_water && head_y < env.water_surface_y - 0.05f;
    if (submerged && !state_.head_submerged)
      emit(SwimEvent::HeadSubmerged);
    if (!submerged && state_.head_submerged)
      emit(SwimEvent::HeadSurfaced);
    state_.head_submerged = submerged;
    if (buoyant)
      state_.mode = submerged ? SwimMode::Diving : SwimMode::Swimming;

    if (submerged) {
      state_.oxygen = detail::clampf(
          state_.oxygen - 100.0f / params_.oxygen_seconds * dt,
          0.0f, 100.0f);
      if (state_.oxygen <= 0.0f) {
        if (!state_.oxygen_empty_reported) {
          state_.oxygen_empty_reported = true;
          state_.suffocation_timer = 0.0f;
          emit(SwimEvent::OxygenEmpty);
        }
        state_.suffocation_timer += dt;
        while (state_.suffocation_timer >= 1.0f) {
          state_.suffocation_timer -= 1.0f;
          emit(SwimEvent::SuffocationDamage);
        }
      }
    } else {
      state_.oxygen = detail::clampf(
          state_.oxygen + params_.oxygen_refill * dt, 0.0f, 100.0f);
      if (state_.oxygen > 0.0f) {
        state_.oxygen_empty_reported = false;
        state_.suffocation_timer = 0.0f;
      }
    }
    return MoveError::None;
  }

 private:
  SwimParams params_;
  SwimState state_;
};

// Adapter: build a swim environment from shallow-water
// queries at (x,z). Returns false off-grid (caller keeps
// the previous environment; never fakes dry land).
inline bool swim_env_from_shallow(const world::ShallowWater& water,
                                  float x, float z,
                                  float bed_y,
                                  SwimEnvironment* out) {
  auto wading = water.wading_at(x, z);
  auto surface = water.surface_at(x, z);
  auto flow = water.flow_velocity(x, z);
  if (!wading || !surface || !flow || !out) return false;
  out->has_water = wading->depth_m > 0.0f;
  out->water_surface_y = *surface;
  out->bed_y = bed_y;
  out->flow_velocity = {flow->x, 0.0f, flow->z};
  return true;
}

// ---- Climbing ---------------------------------------------------------

struct ClimbSurface {
  Vec3 normal{0.0f, 0.0f, 1.0f};  // outward from wall
  std::string material;           // e.g. "rock", "wood", "ice"
  bool climbable = true;          // designer tag
  float width_m = 4.0f;           // lateral extent (u: 0..width)
  float height_m = 6.0f;          // vertical extent (v: 0..height)
  float wetness = 0.0f;           // 0 dry .. 1 soaked (rain)
};

struct ClimbParams {
  std::set<std::string> allowed_materials{"rock", "wood", "brick",
                                          "vine"};
  float up_speed_ms = 0.8f;
  float down_speed_ms = 1.0f;
  float lateral_speed_ms = 0.6f;
  float base_drain = 2.0f;     // stamina/s hanging still
  float move_drain = 4.0f;     // extra at full move input
  float wet_drain_mult = 1.8f; // at wetness 1
  float mantle_reach_m = 0.6f; // v within this of top can mantle
  float max_ledge_depth_m = 1.2f;
  float stamina_regen = 10.0f;  // /s while not attached

  bool valid() const {
    return up_speed_ms > 0.0f && down_speed_ms > 0.0f &&
           lateral_speed_ms > 0.0f && base_drain >= 0.0f &&
           wet_drain_mult >= 1.0f && mantle_reach_m > 0.0f;
  }
};

enum class ClimbEvent : std::uint8_t {
  Attached,
  Detached,       // voluntary let-go / jump off
  Slipped,        // stamina exhausted
  MantledTop,     // climbed over the top edge
  ReachedBottom,  // climbed down to v=0, auto-detach
  HitBound,       // pushed against surface extent
};

struct ClimbState {
  bool attached = false;
  float u = 0.0f;  // lateral position on surface
  float v = 0.0f;  // height above surface base
  float stamina = 100.0f;
  ClimbSurface surface{};
};

class Climber {
 public:
  explicit Climber(ClimbParams params = {}) : params_(params) {}
  const ClimbState& state() const { return state_; }
  ClimbState& mutable_state() { return state_; }

  // facing: character forward (xz). Attach requires the
  // designer tag, an allowed material, a wall-like normal
  // and facing into the wall.
  MoveError attach(const ClimbSurface& surface, Vec3 facing,
                   float start_u, float start_v,
                   std::vector<ClimbEvent>* events = nullptr) {
    if (!params_.valid()) return MoveError::InvalidParams;
    if (!surface.climbable ||
        params_.allowed_materials.count(surface.material) == 0 ||
        std::fabs(surface.normal.y) > 0.35f ||
        surface.width_m <= 0.0f || surface.height_m <= 0.0f)
      return MoveError::SurfaceNotClimbable;
    Vec3 f{facing.x, 0.0f, facing.z};
    Vec3 n{surface.normal.x, 0.0f, surface.normal.z};
    if (f.length() < 1e-4f || n.length() < 1e-4f ||
        f.normalized().dot(n.normalized()) > -0.5f)
      return MoveError::BadFacing;
    if (state_.stamina <= 0.0f) return MoveError::NoStamina;
    state_.attached = true;
    state_.surface = surface;
    state_.u = detail::clampf(start_u, 0.0f, surface.width_m);
    state_.v = detail::clampf(start_v, 0.0f, surface.height_m);
    if (events) events->push_back(ClimbEvent::Attached);
    return MoveError::None;
  }

  void detach(bool voluntary,
              std::vector<ClimbEvent>* events = nullptr) {
    if (!state_.attached) return;
    state_.attached = false;
    if (events)
      events->push_back(voluntary ? ClimbEvent::Detached
                                  : ClimbEvent::Slipped);
  }

  // input: x lateral (-1..1), y vertical (-1 down..1 up).
  // ledge_depth_m: walkable depth beyond the top edge,
  // used only for the mantle judgement.
  MoveError step(float dt, float input_x, float input_y,
                 float ledge_depth_m,
                 std::vector<ClimbEvent>* events = nullptr) {
    if (!(dt > 0.0f) || dt > 1.0f || !detail::finite(dt))
      return MoveError::InvalidDt;
    if (!detail::finite(input_x) || !detail::finite(input_y) ||
        std::fabs(input_x) > 1.0f || std::fabs(input_y) > 1.0f)
      return MoveError::InvalidInput;
    if (!state_.attached) {
      state_.stamina = detail::clampf(
          state_.stamina + params_.stamina_regen * dt, 0.0f, 100.0f);
      return MoveError::None;
    }
    auto emit = [&](ClimbEvent e) {
      if (events) events->push_back(e);
    };
    const float wet_mult =
        1.0f + (params_.wet_drain_mult - 1.0f) *
                   detail::clampf(state_.surface.wetness, 0.0f, 1.0f);
    const float effort =
        std::min(1.0f, std::sqrt(input_x * input_x +
                                  input_y * input_y));
    state_.stamina -= (params_.base_drain +
                       params_.move_drain * effort) *
                      wet_mult * dt;
    if (state_.stamina <= 0.0f) {
      state_.stamina = 0.0f;
      state_.attached = false;
      emit(ClimbEvent::Slipped);
      return MoveError::None;
    }

    const float du = input_x * params_.lateral_speed_ms * dt;
    const float dv = (input_y > 0.0f ? input_y * params_.up_speed_ms
                                      : input_y * params_.down_speed_ms) *
                     dt;
    float new_u = state_.u + du;
    float new_v = state_.v + dv;
    bool hit_bound = false;
    if (new_u < 0.0f || new_u > state_.surface.width_m)
      hit_bound = true;
    new_u = detail::clampf(new_u, 0.0f, state_.surface.width_m);

    // Mantle: pushing up within reach of the top with a
    // walkable ledge beyond it.
    if (input_y > 0.0f &&
        state_.v >= state_.surface.height_m - params_.mantle_reach_m &&
        ledge_depth_m >= 0.4f &&
        ledge_depth_m <= params_.max_ledge_depth_m) {
      state_.v = state_.surface.height_m;
      state_.attached = false;
      emit(ClimbEvent::MantledTop);
      return MoveError::None;
    }
    if (new_v >= state_.surface.height_m) {
      new_v = state_.surface.height_m;
      hit_bound = true;  // top reached but cannot mantle
    }
    state_.u = new_u;
    state_.v = new_v;
    if (state_.v <= 0.0f && input_y < 0.0f) {
      state_.v = 0.0f;
      state_.attached = false;
      emit(ClimbEvent::ReachedBottom);
      return MoveError::None;
    }
    if (hit_bound) emit(ClimbEvent::HitBound);
    return MoveError::None;
  }

 private:
  ClimbParams params_;
  ClimbState state_;
};

// ---- Gliding ----------------------------------------------------------

struct GlideParams {
  float trim_speed_ms = 11.0f;     // best-glide airspeed
  float max_glide_ratio = 8.0f;    // horizontal : sink at trim
  float min_deploy_height_m = 3.0f;
  float min_deploy_fall_ms = 2.0f;  // either condition deploys
  float stall_speed_ms = 6.0f;
  float max_speed_ms = 24.0f;       // dive limit
  float pitch_accel = 6.0f;         // speed change per pitch unit/s
  float turn_rate_rad_s = 0.9f;     // at full bank, trim speed
  float stamina_drain = 3.0f;       // /s deployed
  float stamina_regen = 10.0f;      // /s folded on ground

  bool valid() const {
    return trim_speed_ms > stall_speed_ms &&
           max_speed_ms > trim_speed_ms && max_glide_ratio > 1.0f &&
           min_deploy_height_m >= 0.0f && stamina_drain >= 0.0f;
  }
  // Simplified polar: ratio peaks at trim, falls off
  // quadratically with speed error, floored at 1.5.
  float glide_ratio(float speed_ms) const {
    const float err = (speed_ms - trim_speed_ms) / trim_speed_ms;
    return std::max(1.5f, max_glide_ratio * (1.0f - 1.6f * err * err));
  }
  float sink_rate(float speed_ms) const {
    return speed_ms / glide_ratio(speed_ms);
  }
};

enum class GlideEvent : std::uint8_t {
  Deployed,
  Folded,           // voluntary
  Collapsed,        // stamina exhausted
  Stalled,          // speed below stall, nose drops
  LandedSafe,
  LandedHard,       // damage-worthy arrival
  Crashed,
};

enum class LandingQuality : std::uint8_t { Safe, Hard, Crash };

struct GlideState {
  bool deployed = false;
  Vec3 position{};
  float heading_rad = 0.0f;  // 0 = +z, CCW positive
  float speed_ms = 0.0f;     // airspeed along flight path
  float stamina = 100.0f;
  bool stalled = false;
};

struct GlideInput {
  float pitch = 0.0f;  // -1 climb/slow .. +1 dive/fast
  float bank = 0.0f;   // -1 left .. +1 right
};

class Glider {
 public:
  explicit Glider(GlideParams params = {}) : params_(params) {}
  const GlideParams& params() const { return params_; }
  const GlideState& state() const { return state_; }
  GlideState& mutable_state() { return state_; }

  static LandingQuality judge_landing(float vertical_speed_ms,
                                      float horizontal_speed_ms) {
    const float v = std::fabs(vertical_speed_ms);
    if (v <= 2.5f && horizontal_speed_ms <= 14.0f)
      return LandingQuality::Safe;
    if (v <= 5.0f && horizontal_speed_ms <= 20.0f)
      return LandingQuality::Hard;
    return LandingQuality::Crash;
  }

  MoveError deploy(bool airborne, float height_above_ground_m,
                   float fall_speed_ms, float forward_speed_ms,
                   std::vector<GlideEvent>* events = nullptr) {
    if (!params_.valid()) return MoveError::InvalidParams;
    if (state_.deployed) return MoveError::AlreadyDeployed;
    if (!airborne) return MoveError::NotAirborne;
    if (height_above_ground_m < params_.min_deploy_height_m &&
        fall_speed_ms < params_.min_deploy_fall_ms)
      return MoveError::TooLow;
    if (state_.stamina <= 0.0f) return MoveError::NoStamina;
    state_.deployed = true;
    state_.stalled = false;
    // Wing catches the existing motion: entry speed is the
    // larger of forward speed and a fraction of fall speed,
    // floored near stall so deployment is never free lift.
    state_.speed_ms = detail::clampf(
        std::max(forward_speed_ms, fall_speed_ms * 0.7f),
        params_.stall_speed_ms * 0.9f, params_.max_speed_ms);
    if (events) events->push_back(GlideEvent::Deployed);
    return MoveError::None;
  }

  void fold(bool voluntary,
            std::vector<GlideEvent>* events = nullptr) {
    if (!state_.deployed) return;
    state_.deployed = false;
    if (events)
      events->push_back(voluntary ? GlideEvent::Folded
                                  : GlideEvent::Collapsed);
  }

  // ground_y: terrain height under the glider. On landing
  // the glider folds and emits the judged quality; the
  // caller applies damage/animation.
  MoveError step(float dt, const GlideInput& input, float ground_y,
                 std::vector<GlideEvent>* events = nullptr) {
    if (!(dt > 0.0f) || dt > 1.0f || !detail::finite(dt))
      return MoveError::InvalidDt;
    if (!detail::finite(input.pitch) || !detail::finite(input.bank) ||
        std::fabs(input.pitch) > 1.0f ||
        std::fabs(input.bank) > 1.0f)
      return MoveError::InvalidInput;
    auto emit = [&](GlideEvent e) {
      if (events) events->push_back(e);
    };
    if (!state_.deployed) {
      state_.stamina = detail::clampf(
          state_.stamina + params_.stamina_regen * dt, 0.0f, 100.0f);
      return MoveError::None;
    }

    state_.stamina -= params_.stamina_drain * dt;
    if (state_.stamina <= 0.0f) {
      state_.stamina = 0.0f;
      state_.deployed = false;
      emit(GlideEvent::Collapsed);
      return MoveError::None;
    }

    // Speed: pitch trades height for speed; drag pulls
    // toward trim; turning bleeds speed.
    float accel = input.pitch * params_.pitch_accel +
                  (params_.trim_speed_ms - state_.speed_ms) * 0.25f -
                  std::fabs(input.bank) * 1.2f;
    if (state_.stalled) accel += 4.0f;  // nose drop recovers speed
    state_.speed_ms = detail::clampf(state_.speed_ms + accel * dt,
                                     2.0f, params_.max_speed_ms);
    const bool now_stalled = state_.speed_ms < params_.stall_speed_ms;
    if (now_stalled && !state_.stalled) emit(GlideEvent::Stalled);
    state_.stalled = now_stalled;

    // Turn: rate scales down at high speed (wider radius).
    const float turn = input.bank * params_.turn_rate_rad_s *
                       (params_.trim_speed_ms /
                        std::max(state_.speed_ms, 1.0f));
    state_.heading_rad += turn * dt;

    float sink = params_.sink_rate(state_.speed_ms);
    if (state_.stalled) sink += 3.5f;  // mushy descent
    if (input.pitch < 0.0f)
      sink *= 1.0f + input.pitch * 0.35f;  // flare trades speed
    const float horizontal =
        std::sqrt(std::max(0.0f, state_.speed_ms * state_.speed_ms -
                                     sink * sink));
    state_.position.x +=
        std::sin(state_.heading_rad) * horizontal * dt;
    state_.position.z +=
        std::cos(state_.heading_rad) * horizontal * dt;
    state_.position.y -= sink * dt;

    if (state_.position.y <= ground_y) {
      state_.position.y = ground_y;
      state_.deployed = false;
      switch (judge_landing(sink, horizontal)) {
        case LandingQuality::Safe: emit(GlideEvent::LandedSafe); break;
        case LandingQuality::Hard: emit(GlideEvent::LandedHard); break;
        case LandingQuality::Crash: emit(GlideEvent::Crashed); break;
      }
    }
    return MoveError::None;
  }

  // Current sink/horizontal for HUD or landing preview.
  float current_sink_ms() const {
    if (!state_.deployed) return 0.0f;
    float sink = params_.sink_rate(state_.speed_ms);
    if (state_.stalled) sink += 3.5f;
    return sink;
  }

 private:
  GlideParams params_;
  GlideState state_;
};

}  // namespace wf::movement
