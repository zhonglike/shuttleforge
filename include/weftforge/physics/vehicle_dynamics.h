#pragma once

// Shuttleforge four-wheel vehicle dynamics, CPU reference
// layer (2026-12-25, clean-room; proposal scope
// docs/design/VEHICLE_SYSTEM_PROPOSAL.md LandVehicle).
//
// Complements, does not replace: framework/racing.h
// (planar bicycle model, racing slice) and
// framework/vehicle_core.h (A11 identity/occupancy/save
// skeleton). This layer adds what those lack: per-wheel
// raycast suspension (spring/damper against the P3
// heightfield), Ackermann steering geometry, longitudinal
// + lateral tire force curves with a friction cap,
// longitudinal/lateral load transfer, slope gravity with
// brake hold, handbrake slide, and wading drag fed by the
// shallow-water wading query. Fixed-step deterministic.
//
// Scope honesty: arcade-grade model, NOT a Pacejka tire,
// no drivetrain gears/clutch, no chassis collision, no
// rendering/camera, not wired into VehicleCore or the
// rigid solver. Driving feel is NOT_VERIFIED -- nobody
// has driven this; numbers are magnitude-checked only.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <utility>
#include <optional>

#include "weftforge/core/math.h"
#include "weftforge/physics/terrain_collision.h"
#include "weftforge/world/shallow_water.h"

namespace wf::physics {

enum class VehicleError : std::uint8_t {
  None = 0,
  InvalidParams,
  InvalidInput,
  InvalidDt,
};

struct VehicleParams {
  float mass_kg = 1200.0f;
  float wheelbase_m = 2.7f;
  float track_m = 1.6f;
  float cg_height_m = 0.55f;
  float cg_front_fraction = 0.52f;  // weight on front axle
  float suspension_rest_m = 0.45f;  // attach height above
                                    // wheel center at rest
  float suspension_travel_m = 0.30f;
  float spring_n_per_m = 30000.0f;  // per wheel
  float damper_n_per_ms = 3500.0f;  // per wheel
  float wheel_radius_m = 0.33f;
  float engine_force_n = 9000.0f;
  float brake_force_n = 16000.0f;
  float max_steer_rad = 0.55f;
  float grip_mu = 1.0f;
  float cornering_stiffness = 45000.0f;  // N per m/s slip vel
  float drag_coeff = 2.2f;               // F = c v^2
  float rolling_coeff = 0.012f;
  float wading_drag_n_per_ms = 2600.0f;  // at drag_factor 1
  float intake_depth_m = 0.60f;          // engine drowns above

  bool valid() const {
    auto pos = [](float v) { return v > 0.0f && std::isfinite(v); };
    return pos(mass_kg) && pos(wheelbase_m) && pos(track_m) &&
           pos(cg_height_m) && cg_front_fraction > 0.0f &&
           cg_front_fraction < 1.0f && pos(suspension_rest_m) &&
           pos(suspension_travel_m) &&
           suspension_travel_m < suspension_rest_m &&
           pos(spring_n_per_m) && damper_n_per_ms >= 0.0f &&
           pos(wheel_radius_m) && pos(engine_force_n) &&
           pos(brake_force_n) && pos(max_steer_rad) &&
           max_steer_rad < 1.2f && pos(grip_mu) &&
           pos(cornering_stiffness) && drag_coeff >= 0.0f &&
           rolling_coeff >= 0.0f && wading_drag_n_per_ms >= 0.0f &&
           pos(intake_depth_m);
  }
  // Static per-wheel spring compression under weight,
  // front/rear by cg distribution (analytic reference).
  float static_compression_front_m() const {
    return mass_kg * 9.81f * cg_front_fraction /
           (2.0f * spring_n_per_m);
  }
  float static_compression_rear_m() const {
    return mass_kg * 9.81f * (1.0f - cg_front_fraction) /
           (2.0f * spring_n_per_m);
  }
  // Chassis origin height above flat ground at rest
  // (mean compression; pitch settles the difference).
  float rest_height_m() const {
    float mean_c = (static_compression_front_m() +
                    static_compression_rear_m()) *
                   0.5f;
    return wheel_radius_m + suspension_rest_m - mean_c;
  }
};

struct VehicleDriveInput {
  float throttle = 0.0f;   // [0,1]
  float brake = 0.0f;      // [0,1]
  float steer = 0.0f;      // [-1,1] of max_steer, + = left
  bool handbrake = false;
  bool valid() const {
    return throttle >= 0.0f && throttle <= 1.0f && brake >= 0.0f &&
           brake <= 1.0f && steer >= -1.0f && steer <= 1.0f &&
           std::isfinite(throttle) && std::isfinite(brake) &&
           std::isfinite(steer);
  }
};

// Wheel order: 0 FL, 1 FR, 2 RL, 3 RR (left = +lateral).
struct WheelTelemetry {
  float compression_m = 0.0f;
  float load_n = 0.0f;
  float ground_height_m = 0.0f;
  bool grounded = false;
  float steer_rad = 0.0f;
};

struct VehicleTelemetry4 {
  float speed_mps = 0.0f;
  float forward_mps = 0.0f;
  float lateral_mps = 0.0f;
  float yaw_rate_rad_s = 0.0f;
  float longitudinal_accel = 0.0f;
  float lateral_accel = 0.0f;
  float front_axle_load_n = 0.0f;
  float rear_axle_load_n = 0.0f;
  bool sliding = false;
  bool brake_hold = false;    // parked on slope by brake
  bool engine_drowned = false;
  std::array<WheelTelemetry, 4> wheels{};
};

struct AckermannAngles {
  float inner_rad = 0.0f;
  float outer_rad = 0.0f;
  float turn_radius_m = 0.0f;  // to rear-axle center; inf = straight
};

// Ackermann geometry for a center steer angle: the inner
// front wheel steers more than the outer so both point at
// one turn center on the rear axle line.
// cot(outer) - cot(inner) = track / wheelbase.
inline AckermannAngles ackermann(float center_steer_rad,
                                 float wheelbase_m,
                                 float track_m) {
  AckermannAngles a;
  if (std::fabs(center_steer_rad) < 1e-6f) {
    a.turn_radius_m = std::numeric_limits<float>::infinity();
    return a;
  }
  float radius = wheelbase_m / std::tan(std::fabs(center_steer_rad));
  float inner = std::atan(wheelbase_m / (radius - track_m * 0.5f));
  float outer = std::atan(wheelbase_m / (radius + track_m * 0.5f));
  float sign = center_steer_rad > 0.0f ? 1.0f : -1.0f;
  a.inner_rad = sign * inner;
  a.outer_rad = sign * outer;
  a.turn_radius_m = radius;
  return a;
}

class VehicleDynamics {
 public:
  explicit VehicleDynamics(VehicleParams params = {})
      : params_(params) {
    position_ = {0.0f, params_.rest_height_m(), 0.0f};
  }

  const VehicleParams& params() const { return params_; }
  Vec3 position() const { return position_; }
  Vec3 velocity() const { return velocity_; }
  float heading_rad() const { return heading_; }
  float pitch_rad() const { return pitch_; }
  float roll_rad() const { return roll_; }
  const VehicleTelemetry4& telemetry() const { return telemetry_; }

  void reset(Vec3 position, float heading_rad) {
    position_ = position;
    heading_ = heading_rad;
    velocity_ = {};
    yaw_rate_ = 0.0f;
    pitch_ = roll_ = 0.0f;
    prev_compression_.fill(0.0f);
    telemetry_ = {};
  }

  // One fixed step. ground == nullptr means flat y=0.
  // Off-grid wheels get no ground (never fake flat).
  // wading: caller feeds ShallowWater::wading_at at the
  // chassis position; nullopt = dry/unknown, treated dry
  // only when the caller passes nullopt deliberately.
  VehicleError step(const VehicleDriveInput& in, float dt,
                    const HeightfieldGrid* ground = nullptr,
                    std::optional<world::WadingSample> wading =
                        std::nullopt) {
    if (!params_.valid()) return VehicleError::InvalidParams;
    if (!in.valid()) return VehicleError::InvalidInput;
    if (!(dt > 0.0f) || dt > 0.05f || !std::isfinite(dt))
      return VehicleError::InvalidDt;

    const float g = 9.81f;
    const Vec3 fwd{std::cos(heading_), 0.0f, std::sin(heading_)};
    const Vec3 left{-std::sin(heading_), 0.0f, std::cos(heading_)};
    float vf = velocity_.x * fwd.x + velocity_.z * fwd.z;
    float vl = velocity_.x * left.x + velocity_.z * left.z;

    // ---- per-wheel suspension against terrain ----
    const float half_wb = params_.wheelbase_m * 0.5f;
    const float half_tr = params_.track_m * 0.5f;
    // local: +x forward, +z left
    const std::array<std::pair<float, float>, 4> local{{
        {half_wb, half_tr}, {half_wb, -half_tr},
        {-half_wb, half_tr}, {-half_wb, -half_tr}}};
    float steer_center = in.steer * params_.max_steer_rad;
    AckermannAngles ack =
        ackermann(steer_center, params_.wheelbase_m, params_.track_m);
    float total_susp_force = 0.0f;
    int grounded = 0;
    std::array<float, 4> ground_h{};
    for (int i = 0; i < 4; ++i) {
      Vec3 wp = position_ + fwd * local[i].first +
                left * local[i].second;
      WheelTelemetry& wt = telemetry_.wheels[i];
      wt.steer_rad = (i < 2)
                         ? ((in.steer > 0.0f) == (local[i].second > 0.0f)
                                ? ack.inner_rad
                                : ack.outer_rad)
                         : 0.0f;
      if (in.steer == 0.0f) wt.steer_rad = 0.0f;
      std::optional<float> gh;
      if (ground) {
        auto s = ground->sample(wp.x, wp.z);
        if (s) gh = s->height;
      } else {
        gh = 0.0f;
      }
      if (!gh) {
        wt.grounded = false;
        wt.compression_m = 0.0f;
        wt.load_n = 0.0f;
        prev_compression_[i] = 0.0f;
        ground_h[i] = position_.y - params_.rest_height_m();
        continue;
      }
      ground_h[i] = *gh;
      wt.ground_height_m = *gh;
      // Attach point height incl. pitch/roll tilt.
      float attach_y = position_.y + std::sin(pitch_) * local[i].first -
                       std::sin(roll_) * local[i].second;
      float wheel_center_rest_y =
          attach_y - params_.suspension_rest_m;
      float compression =
          (*gh + params_.wheel_radius_m) - wheel_center_rest_y;
      compression = std::clamp(compression, 0.0f,
                               params_.suspension_travel_m);
      float comp_rate = (compression - prev_compression_[i]) / dt;
      prev_compression_[i] = compression;
      float force = params_.spring_n_per_m * compression +
                    params_.damper_n_per_ms * comp_rate;
      force = std::max(0.0f, force);
      wt.compression_m = compression;
      wt.load_n = force;
      wt.grounded = compression > 0.0f;
      if (wt.grounded) ++grounded;
      total_susp_force += force;
    }

    // Vertical dynamics.
    float ay = total_susp_force / params_.mass_kg - g;
    velocity_.y += ay * dt;
    position_.y += velocity_.y * dt;
    // Hard floor guard: chassis never sinks below terrain
    // center height + wheel radius (suspension bottom-out).
    {
      std::optional<float> ch;
      if (ground) {
        auto s = ground->sample(position_.x, position_.z);
        if (s) ch = s->height;
      } else {
        ch = 0.0f;
      }
      if (ch) {
        float floor_y = *ch + params_.wheel_radius_m + 0.05f;
        if (position_.y < floor_y) {
          position_.y = floor_y;
          velocity_.y = std::max(0.0f, velocity_.y);
        }
      }
    }

    // Pitch/roll settle toward ground plane fit + load
    // transfer tilt (visual/telemetry state, smoothed).
    float target_pitch = std::atan2(
        (ground_h[0] + ground_h[1] - ground_h[2] - ground_h[3]) *
            0.5f,
        params_.wheelbase_m);
    // Static pitch offset so front/rear compression match
    // the cg distribution at equilibrium on flat ground.
    target_pitch -= (params_.static_compression_front_m() -
                     params_.static_compression_rear_m()) /
                    params_.wheelbase_m;
    float target_roll = std::atan2(
        (ground_h[0] + ground_h[2] - ground_h[1] - ground_h[3]) *
            0.5f,
        params_.track_m);
    float blend = std::min(1.0f, dt * 6.0f);
    pitch_ += (target_pitch - pitch_) * blend;
    roll_ += (target_roll - roll_) * blend;

    // ---- slope gravity (horizontal component) ----
    float slope_af = 0.0f, slope_al = 0.0f;
    if (ground) {
      auto s = ground->sample(position_.x, position_.z);
      if (s) {
        Vec3 n = s->normal;
        // a = g_vec - (g_vec . n) n, g_vec = (0,-g,0)
        Vec3 a{n.x * n.y * g, 0.0f, n.z * n.y * g};
        // sign: downhill is -gradient; n.x = -dhdx/|..|
        // so a.x = -g*dhdx/(1+|grad|^2) = g*n.x*n.y. ok.
        slope_af = a.x * fwd.x + a.z * fwd.z;
        slope_al = a.x * left.x + a.z * left.z;
      }
    }

    // ---- load transfer (axle normal loads) ----
    float weight = params_.mass_kg * g;
    float long_transfer = params_.mass_kg * last_long_accel_ *
                          params_.cg_height_m / params_.wheelbase_m;
    float front_load =
        weight * params_.cg_front_fraction - long_transfer;
    float rear_load =
        weight * (1.0f - params_.cg_front_fraction) + long_transfer;
    front_load = std::max(0.0f, front_load);
    rear_load = std::max(0.0f, rear_load);
    telemetry_.front_axle_load_n = front_load;
    telemetry_.rear_axle_load_n = rear_load;

    // ---- longitudinal forces ----
    telemetry_.engine_drowned =
        wading && wading->depth_m > params_.intake_depth_m;
    float engine = in.throttle * params_.engine_force_n *
                   (telemetry_.engine_drowned ? 0.0f : 1.0f);
    // Traction cap by driven-axle (AWD simplification:
    // whole weight) friction.
    float traction_cap = params_.grip_mu * (front_load + rear_load);
    engine = std::min(engine, traction_cap);
    float brake_force = in.brake * params_.brake_force_n +
                        (in.handbrake ? params_.brake_force_n * 0.6f
                                      : 0.0f);
    float drag = params_.drag_coeff * vf * std::fabs(vf);
    float rolling = params_.rolling_coeff * weight *
                    (vf > 0.01f ? 1.0f : (vf < -0.01f ? -1.0f : 0.0f));
    float wading_drag = 0.0f;
    if (wading)
      wading_drag = params_.wading_drag_n_per_ms *
                    wading->drag_factor * vf;

    float ground_factor = grounded > 0 ? 1.0f : 0.0f;
    float f_long = (engine - drag - rolling - wading_drag) *
                   ground_factor;

    // Brake hold: strong brake at near-zero speed holds
    // against slope gravity (static friction), no creep.
    telemetry_.brake_hold = false;
    float slope_force = slope_af * params_.mass_kg;
    if (grounded > 0 && in.brake > 0.5f && std::fabs(vf) < 0.5f &&
        brake_force >= std::fabs(slope_force) &&
        engine < brake_force) {
      vf = 0.0f;
      telemetry_.brake_hold = true;
      f_long = 0.0f;
    } else if (grounded > 0 && brake_force > 0.0f &&
               std::fabs(vf) > 1e-4f) {
      // Brake opposes motion, never reverses it alone.
      float decel = brake_force / params_.mass_kg * dt;
      float new_vf = vf - std::copysign(std::min(decel, std::fabs(vf)), vf);
      f_long += (new_vf - vf) / dt * params_.mass_kg;
    }

    float a_long = f_long / params_.mass_kg + slope_af * ground_factor;
    if (telemetry_.brake_hold) a_long = 0.0f;
    if (telemetry_.brake_hold) vf = 0.0f;
    last_long_accel_ = a_long;

    // ---- lateral tire force + yaw (bicycle core) ----
    float lat_cap = params_.grip_mu * (front_load + rear_load);
    if (in.handbrake) lat_cap *= 0.45f;  // rear breaks loose
    float f_lat = -vl * params_.cornering_stiffness * ground_factor;
    telemetry_.sliding = std::fabs(f_lat) > lat_cap && grounded > 0;
    f_lat = std::clamp(f_lat, -lat_cap, lat_cap);
    float a_lat = f_lat / params_.mass_kg + slope_al * ground_factor;

    float yaw_target = 0.0f;
    if (grounded > 0 && std::fabs(steer_center) > 1e-6f)
      yaw_target = vf / params_.wheelbase_m *
                   std::tan(steer_center);
    float yaw_blend = std::min(1.0f, dt * (in.handbrake ? 3.0f : 8.0f));
    yaw_rate_ += (yaw_target - yaw_rate_) * yaw_blend;
    heading_ += yaw_rate_ * dt;
    // Lateral velocity rotates with chassis: keep world
    // velocity consistent by recomposing below; the
    // kinematic yaw above plus lateral damping gives the
    // slide-then-grip behavior.

    // Integrate world velocity along the axes the forces
    // were computed in, THEN turn the chassis. Next step
    // re-derives vf/vl from world velocity, so when the
    // heading rotates faster than the velocity direction
    // (handbrake, grip cap) a real lateral slide appears
    // instead of being recomposed away.
    velocity_.x += (fwd.x * a_long + left.x * a_lat) * dt;
    velocity_.z += (fwd.z * a_long + left.z * a_lat) * dt;
    if (telemetry_.brake_hold) {
      velocity_.x = 0.0f;
      velocity_.z = 0.0f;
    }
    position_.x += velocity_.x * dt;
    position_.z += velocity_.z * dt;
    // Telemetry in the new chassis frame.
    {
      Vec3 nf{std::cos(heading_), 0.0f, std::sin(heading_)};
      Vec3 nl{-std::sin(heading_), 0.0f, std::cos(heading_)};
      vf = velocity_.x * nf.x + velocity_.z * nf.z;
      vl = velocity_.x * nl.x + velocity_.z * nl.z;
    }

    telemetry_.speed_mps =
        std::sqrt(velocity_.x * velocity_.x +
                  velocity_.z * velocity_.z);
    telemetry_.forward_mps = vf;
    telemetry_.lateral_mps = vl;
    telemetry_.yaw_rate_rad_s = yaw_rate_;
    telemetry_.longitudinal_accel = a_long;
    telemetry_.lateral_accel = a_lat;
    return VehicleError::None;
  }

  std::uint64_t state_hash() const {
    std::uint64_t h = 1469598103934665603ull;
    auto mixf = [&h](float v) {
      std::uint32_t bits;
      std::memcpy(&bits, &v, 4);
      for (int i = 0; i < 4; ++i) {
        h ^= (bits >> (i * 8)) & 0xffu;
        h *= 1099511628211ull;
      }
    };
    mixf(position_.x); mixf(position_.y); mixf(position_.z);
    mixf(velocity_.x); mixf(velocity_.y); mixf(velocity_.z);
    mixf(heading_); mixf(yaw_rate_);
    return h;
  }

 private:
  VehicleParams params_;
  Vec3 position_{};
  Vec3 velocity_{};
  float heading_ = 0.0f;
  float yaw_rate_ = 0.0f;
  float pitch_ = 0.0f;
  float roll_ = 0.0f;
  float last_long_accel_ = 0.0f;
  std::array<float, 4> prev_compression_{};
  VehicleTelemetry4 telemetry_{};
};

}  // namespace wf::physics
