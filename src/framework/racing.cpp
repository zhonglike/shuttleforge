#include "weftforge/framework/racing.h"

#include <algorithm>
#include <cmath>

#include "weftforge/core/filesystem.h"
#include "weftforge/core/serialization.h"

namespace wf::framework {
namespace {
constexpr double kGravity = 9.81;
Status range_error(const char* field) {
  return make_error(ErrorCode::OutOfRange,
                    std::string("vehicle tuning out of range: ") + field);
}
bool in(double v, double lo, double hi) {
  return std::isfinite(v) && v >= lo && v <= hi;
}
}  // namespace

Status VehicleTuning::validate() const {
  if (!in(mass_kg, 600, 2500)) return range_error("mass_kg");
  if (!in(engine_force_n, 2000, 30000)) return range_error("engine_force_n");
  if (!in(brake_force_n, 4000, 40000)) return range_error("brake_force_n");
  if (!in(drag_coeff, 0.5, 6.0)) return range_error("drag_coeff");
  if (!in(rolling_coeff, 0.002, 0.05)) return range_error("rolling_coeff");
  if (!in(grip_mu, 0.3, 2.0)) return range_error("grip_mu");
  if (!in(wheelbase_m, 1.8, 4.0)) return range_error("wheelbase_m");
  if (!in(max_steer_rad, 0.1, 1.0)) return range_error("max_steer_rad");
  return ok_status();
}

Status DriverInput::validate() const {
  if (!in(throttle, 0, 1) || !in(brake, 0, 1) || !in(steer, -1, 1))
    return make_error(ErrorCode::OutOfRange, "driver input out of range");
  return ok_status();
}

double VehicleState::speed_mps() const { return std::hypot(vx, vz); }
double VehicleState::forward_speed_mps() const {
  return vx * std::cos(heading_rad) + vz * std::sin(heading_rad);
}
double VehicleState::lateral_speed_mps() const {
  return -vx * std::sin(heading_rad) + vz * std::cos(heading_rad);
}

Status Vehicle::apply_tuning(const VehicleTuning& tuning) {
  Status s = tuning.validate();
  if (!s.ok()) return s;
  tuning_ = tuning;
  return ok_status();
}

Result<VehicleTelemetry> Vehicle::step(const DriverInput& input, double dt) {
  if (Status s = input.validate(); !s.ok()) return s.error();
  if (!in(dt, 1e-6, 0.1))
    return make_error(ErrorCode::OutOfRange, "vehicle dt out of range");
  const VehicleTuning& t = tuning_;
  const double fwd = state_.forward_speed_mps();
  const double lat = state_.lateral_speed_mps();
  const double speed = state_.speed_mps();

  // Longitudinal forces (forward positive).
  double force = input.throttle * t.engine_force_n;
  if (fwd > 0.01) force -= input.brake * t.brake_force_n;
  else if (fwd < -0.01) force += input.brake * t.brake_force_n;
  force -= t.drag_coeff * speed * std::abs(fwd);
  if (std::abs(fwd) > 0.01)
    force -= std::copysign(t.rolling_coeff * t.mass_kg * kGravity, fwd);
  double accel_long = force / t.mass_kg;

  // Bicycle steering: yaw rate from steer angle and
  // forward speed; lateral tire force resists lateral
  // velocity (grip), capped by the friction circle shared
  // with longitudinal acceleration.
  const double steer_rad = input.steer * t.max_steer_rad;
  const double yaw_rate =
      (std::abs(fwd) > 0.01)
          ? fwd / t.wheelbase_m * std::tan(steer_rad)
          : 0.0;
  // Desired lateral accel: kill lateral velocity with a
  // first-order tire response plus centripetal demand.
  double accel_lat = -lat * 8.0 + fwd * yaw_rate;
  const double limit = t.grip_mu * kGravity;
  const double demand = std::hypot(accel_long, accel_lat);
  bool sliding = false;
  if (demand > limit && demand > 0.0) {
    const double scale = limit / demand;
    accel_long *= scale;
    accel_lat *= scale;
    sliding = true;
  }

  // Integrate in body frame, then rotate to world.
  const double new_fwd = fwd + accel_long * dt;
  const double new_lat = lat + accel_lat * dt;
  state_.heading_rad += yaw_rate * dt;
  const double c = std::cos(state_.heading_rad);
  const double s = std::sin(state_.heading_rad);
  state_.vx = new_fwd * c - new_lat * s;
  state_.vz = new_fwd * s + new_lat * c;
  state_.x += state_.vx * dt;
  state_.z += state_.vz * dt;

  VehicleTelemetry telemetry;
  telemetry.speed_mps = state_.speed_mps();
  telemetry.lateral_accel_mps2 = accel_lat;
  telemetry.longitudinal_accel_mps2 = accel_long;
  telemetry.sliding = sliding;
  return telemetry;
}

Status Track::validate() const {
  if (gates_.size() < 3)
    return make_error(ErrorCode::InvalidArgument, "track needs >= 3 gates");
  if (!in(radius_, 1.0, 100.0))
    return make_error(ErrorCode::OutOfRange, "gate radius out of range");
  for (const TrackGate& g : gates_)
    if (!std::isfinite(g.x) || !std::isfinite(g.z))
      return make_error(ErrorCode::InvalidArgument, "gate not finite");
  return ok_status();
}

double Track::length_m() const {
  double total = 0.0;
  for (std::size_t i = 0; i < gates_.size(); ++i) {
    const TrackGate& a = gates_[i];
    const TrackGate& b = gates_[(i + 1) % gates_.size()];
    total += std::hypot(b.x - a.x, b.z - a.z);
  }
  return total;
}

bool LapTimer::update(double x, double z, double dt) {
  progress_.lap_time_s += dt;
  sector_time_s_ += dt;
  const TrackGate& gate = track_.gate(progress_.next_gate);
  if (std::hypot(x - gate.x, z - gate.z) > track_.gate_radius_m())
    return false;
  progress_.sector_times_s.push_back(sector_time_s_);
  sector_time_s_ = 0.0;
  progress_.next_gate = (progress_.next_gate + 1) % track_.gate_count();
  if (progress_.next_gate == 0) {
    ++progress_.laps_completed;
    if (progress_.best_lap_s == 0.0 ||
        progress_.lap_time_s < progress_.best_lap_s)
      progress_.best_lap_s = progress_.lap_time_s;
    progress_.lap_time_s = 0.0;
  }
  return true;
}


Status LapTimer::restore_progress(const LapProgress& progress,
                                  double sector_time_s) {
  auto invalid = [](const char* m) {
    return make_error(ErrorCode::InvalidArgument, m);
  };
  if (progress.next_gate >= track_.gate_count())
    return invalid("lap progress next_gate out of range");
  if (!in(progress.lap_time_s, 0.0, 1e9) ||
      !in(progress.best_lap_s, 0.0, 1e9) ||
      !in(sector_time_s, 0.0, 1e9))
    return invalid("lap progress time invalid");
  // Invariants of update(): one sector entry per gate
  // crossing, best set exactly when a lap completed.
  if (progress.laps_completed > progress.sector_times_s.size())
    return invalid("lap progress sector count inconsistent");
  const std::size_t expected = progress.laps_completed *
                                   track_.gate_count() +
                               progress.next_gate;
  if (progress.sector_times_s.size() != expected)
    return invalid("lap progress sector count inconsistent");
  if ((progress.laps_completed == 0) !=
      (progress.best_lap_s == 0.0))
    return invalid("lap progress best lap inconsistent");
  for (double t : progress.sector_times_s)
    if (!in(t, 0.0, 1e9))
      return invalid("lap progress sector time invalid");
  progress_ = progress;
  sector_time_s_ = sector_time_s;
  return ok_status();
}

Result<RacingSession> RacingSession::create(
    const VehicleTuning& tuning, const Track& track) {
  if (auto s = tuning.validate(); !s) return s.error();
  if (auto s = track.validate(); !s) return s.error();
  return RacingSession(tuning, track);
}

Status RacingSession::frame(const DriverInput& input, double dt) {
  auto telemetry = vehicle_.step(input, dt);
  if (!telemetry) return telemetry.error();
  lap_.update(vehicle_.state().x, vehicle_.state().z, dt);
  ++steps_;
  return ok_status();
}

std::uint64_t RacingSession::state_hash() const {
  const auto bytes = serialize_state();
  std::uint64_t h = 1469598103934665603ull;
  for (std::uint8_t b : bytes) {
    h ^= b;
    h *= 1099511628211ull;
  }
  return h;
}

namespace {
// Bounded counts: a corrupt/hostile buffer must not force
// unbounded allocation before validation completes.
constexpr std::uint32_t kMaxStateGates = 4096;
constexpr std::uint32_t kMaxStateSectors = 1048576;
Status read_f64_field(BinaryReader& r, double* out, const char* name) {
  auto got = r.read_f64();
  if (!got) return got.error();
  if (!std::isfinite(got.value()))
    return make_error(ErrorCode::InvalidArgument,
                      std::string("racing state invalid: ") + name);
  *out = got.value();
  return ok_status();
}
}  // namespace

std::vector<std::uint8_t> RacingSession::serialize_state() const {
  BinaryWriter w;
  w.write_header(kStateMagic, kStateVersion);
  const VehicleTuning& t = vehicle_.tuning();
  for (double v : {t.mass_kg, t.engine_force_n, t.brake_force_n,
                   t.drag_coeff, t.rolling_coeff, t.grip_mu,
                   t.wheelbase_m, t.max_steer_rad})
    w.write_f64(v);
  w.write_u32(static_cast<std::uint32_t>(track_.gate_count()));
  for (std::size_t i = 0; i < track_.gate_count(); ++i) {
    w.write_f64(track_.gate(i).x);
    w.write_f64(track_.gate(i).z);
  }
  w.write_f64(track_.gate_radius_m());
  const VehicleState& s = vehicle_.state();
  for (double v : {s.x, s.z, s.heading_rad, s.vx, s.vz})
    w.write_f64(v);
  const LapProgress& p = lap_.progress();
  w.write_u64(static_cast<std::uint64_t>(p.next_gate));
  w.write_u64(static_cast<std::uint64_t>(p.laps_completed));
  w.write_f64(p.lap_time_s);
  w.write_f64(p.best_lap_s);
  w.write_f64(lap_.sector_time_s());
  w.write_u32(static_cast<std::uint32_t>(p.sector_times_s.size()));
  for (double v : p.sector_times_s) w.write_f64(v);
  w.write_u64(steps_);
  w.finalize_with_crc();
  return w.bytes();
}

Status RacingSession::restore_state(
    const std::vector<std::uint8_t>& bytes) {
  BinaryReader r(bytes);
  if (auto s = r.verify_crc(); !s) return s;
  auto header = r.read_header(kStateMagic, kStateVersion, kStateVersion);
  if (!header) return header.error();
  // Parse into candidates; commit only on full success so
  // any rejection retains the live session untouched.
  VehicleTuning tuning;
  double* tuning_fields[] = {&tuning.mass_kg, &tuning.engine_force_n,
                             &tuning.brake_force_n, &tuning.drag_coeff,
                             &tuning.rolling_coeff, &tuning.grip_mu,
                             &tuning.wheelbase_m, &tuning.max_steer_rad};
  const char* tuning_names[] = {"mass_kg", "engine_force_n",
                                "brake_force_n", "drag_coeff",
                                "rolling_coeff", "grip_mu",
                                "wheelbase_m", "max_steer_rad"};
  for (std::size_t i = 0; i < 8; ++i)
    if (auto s = read_f64_field(r, tuning_fields[i], tuning_names[i]);
        !s)
      return s;
  if (auto s = tuning.validate(); !s) return s;
  auto gate_count = r.read_u32();
  if (!gate_count) return gate_count.error();
  if (gate_count.value() < 3 || gate_count.value() > kMaxStateGates)
    return make_error(ErrorCode::InvalidArgument,
                      "racing state gate count invalid");
  std::vector<TrackGate> gates(gate_count.value());
  for (auto& g : gates) {
    if (auto s = read_f64_field(r, &g.x, "gate.x"); !s) return s;
    if (auto s = read_f64_field(r, &g.z, "gate.z"); !s) return s;
  }
  double radius = 0.0;
  if (auto s = read_f64_field(r, &radius, "gate_radius_m"); !s)
    return s;
  Track track(gates, radius);
  if (auto s = track.validate(); !s) return s;
  VehicleState state;
  double* state_fields[] = {&state.x, &state.z, &state.heading_rad,
                            &state.vx, &state.vz};
  const char* state_names[] = {"x", "z", "heading_rad", "vx", "vz"};
  for (std::size_t i = 0; i < 5; ++i)
    if (auto s = read_f64_field(r, state_fields[i], state_names[i]);
        !s)
      return s;
  LapProgress progress;
  auto next_gate = r.read_u64();
  if (!next_gate) return next_gate.error();
  auto laps = r.read_u64();
  if (!laps) return laps.error();
  progress.next_gate = static_cast<std::size_t>(next_gate.value());
  progress.laps_completed = static_cast<std::size_t>(laps.value());
  double sector_time = 0.0;
  if (auto s = read_f64_field(r, &progress.lap_time_s, "lap_time_s");
      !s)
    return s;
  if (auto s = read_f64_field(r, &progress.best_lap_s, "best_lap_s");
      !s)
    return s;
  if (auto s = read_f64_field(r, &sector_time, "sector_time_s"); !s)
    return s;
  auto sector_count = r.read_u32();
  if (!sector_count) return sector_count.error();
  if (sector_count.value() > kMaxStateSectors)
    return make_error(ErrorCode::InvalidArgument,
                      "racing state sector count too large");
  progress.sector_times_s.resize(sector_count.value());
  for (double& v : progress.sector_times_s)
    if (auto s = read_f64_field(r, &v, "sector_times_s"); !s) return s;
  auto steps = r.read_u64();
  if (!steps) return steps.error();
  if (!r.at_end())
    return make_error(ErrorCode::InvalidArgument,
                      "racing state trailing bytes");
  auto created = RacingSession::create(tuning, track);
  if (!created) return created.error();
  RacingSession candidate = created.value();
  candidate.vehicle_.reset_state(state);
  if (auto s = candidate.lap_.restore_progress(progress, sector_time);
      !s)
    return s;
  candidate.steps_ = steps.value();
  *this = candidate;
  return ok_status();
}

Status RacingSession::save_state(const std::string& path) const {
  if (path.empty())
    return make_error(ErrorCode::InvalidArgument,
                      "racing state path empty");
  return fs::write_binary_file_atomic(path, serialize_state());
}

Status RacingSession::load_state(const std::string& path) {
  auto bytes = fs::read_binary_file(path);
  if (!bytes) return bytes.error();
  return restore_state(bytes.value());
}

}  // namespace wf::framework
