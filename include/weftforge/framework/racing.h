#pragma once

// WEFTFORGE framework: M7 Racing basic loop (Q6
// adjudicated WF-M7-BATCH1-REVIEW-001: basic rigid body
// + simplified tire + track + tuning UI playable loop;
// deep vehicle dynamics M10+, not present here).
//
// Deterministic fixed-step vehicle on a ground plane:
// longitudinal engine/brake/drag/rolling resistance,
// bicycle steering geometry, lateral tire grip with a
// friction-circle limit (slide when exceeded), closed
// checkpoint track with lap/sector timing, and a tuning
// model (validated ranges, named rejection, reset) that
// the tuning UI binds to. Same inputs -> bit-identical
// state (no wall clock inside; caller supplies dt).
// Not a deep dynamics model: no suspension, no load
// transfer, no per-wheel slip curves (M10+).

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/result.h"

namespace wf::framework {

struct VehicleTuning {
  double mass_kg = 1200.0;          // [600, 2500]
  double engine_force_n = 9000.0;   // [2000, 30000]
  double brake_force_n = 14000.0;   // [4000, 40000]
  double drag_coeff = 2.2;          // [0.5, 6.0]   F = c*v^2
  double rolling_coeff = 0.012;     // [0.002, 0.05]
  double grip_mu = 1.1;             // [0.3, 2.0] lateral+longitudinal
  double wheelbase_m = 2.7;         // [1.8, 4.0]
  double max_steer_rad = 0.55;      // [0.1, 1.0]
  Status validate() const;
};

struct DriverInput {
  double throttle = 0.0;  // [0,1]
  double brake = 0.0;     // [0,1]
  double steer = 0.0;     // [-1,1] of max_steer
  Status validate() const;
};

struct VehicleState {
  double x = 0.0, z = 0.0;      // ground plane position, m
  double heading_rad = 0.0;      // yaw, 0 = +x
  double vx = 0.0, vz = 0.0;    // world velocity, m/s
  double speed_mps() const;
  double forward_speed_mps() const;   // signed, along heading
  double lateral_speed_mps() const;   // signed, left positive
};

struct VehicleTelemetry {
  double speed_mps = 0.0;
  double lateral_accel_mps2 = 0.0;
  double longitudinal_accel_mps2 = 0.0;
  bool sliding = false;  // friction circle exceeded this step
};

class Vehicle {
 public:
  explicit Vehicle(VehicleTuning tuning) : tuning_(tuning) {}
  const VehicleTuning& tuning() const { return tuning_; }
  // Tuning UI entry point: validated, rejected tuning
  // leaves the previous setup untouched.
  Status apply_tuning(const VehicleTuning& tuning);
  void reset_tuning() { tuning_ = VehicleTuning{}; }
  const VehicleState& state() const { return state_; }
  void reset_state(const VehicleState& state) { state_ = state; }
  // One fixed step. dt must be in (0, 0.1].
  Result<VehicleTelemetry> step(const DriverInput& input, double dt);

 private:
  VehicleTuning tuning_;
  VehicleState state_;
};

// Closed checkpoint track: ordered gates on the ground
// plane; a lap completes when gates are crossed in order
// within gate_radius_m. Sector times per gate.
struct TrackGate {
  double x = 0.0, z = 0.0;
};
class Track {
 public:
  Track(std::vector<TrackGate> gates, double gate_radius_m)
      : gates_(std::move(gates)), radius_(gate_radius_m) {}
  Status validate() const;
  std::size_t gate_count() const { return gates_.size(); }
  double length_m() const;  // closed polyline length
  const TrackGate& gate(std::size_t i) const { return gates_[i]; }
  double gate_radius_m() const { return radius_; }

 private:
  std::vector<TrackGate> gates_;
  double radius_;
};

struct LapProgress {
  std::size_t next_gate = 0;
  std::size_t laps_completed = 0;
  double lap_time_s = 0.0;
  double best_lap_s = 0.0;  // 0 = none yet
  std::vector<double> sector_times_s;
};
class LapTimer {
 public:
  explicit LapTimer(const Track& track) : track_(track) {}
  const LapProgress& progress() const { return progress_; }
  double sector_time_s() const { return sector_time_s_; }
  // Feed vehicle position each step; returns true on the
  // step a gate is crossed.
  bool update(double x, double z, double dt);
  // Restore a persisted progress snapshot (cross-session
  // persistence). Validated: next_gate inside the track,
  // times finite/non-negative, sector count consistent
  // with laps/gates; rejection leaves the timer untouched.
  Status restore_progress(const LapProgress& progress,
                          double sector_time_s);

 private:
  Track track_;
  LapProgress progress_;
  double sector_time_s_ = 0.0;
};

// Racing carrier session: vehicle + track + lap timer as
// one playable unit, mirroring the other carriers'
// session shape (owner-approved persistence acceleration
// 2026-12-17). frame() steps the vehicle then feeds the
// lap timer; illegal input/dt is a named rejection and
// neither vehicle nor timer advances.
class RacingSession {
 public:
  static Result<RacingSession> create(const VehicleTuning& tuning,
                                      const Track& track);
  Status frame(const DriverInput& input, double dt);
  Status apply_tuning(const VehicleTuning& tuning) {
    return vehicle_.apply_tuning(tuning);
  }
  const Vehicle& vehicle() const { return vehicle_; }
  const Track& track() const { return track_; }
  const LapTimer& lap() const { return lap_; }
  std::uint64_t steps() const { return steps_; }
  std::uint64_t state_hash() const;

  // Cross-session binary persistence, isomorphic with the
  // skin/full_3d sessions: magic+version+CRC32 via core
  // serialization, supported version exactly 1, full
  // tuning + track + vehicle/lap state so a fresh
  // process reconstructs without the originals. Unknown
  // versions, corruption, and invalid/inconsistent fields
  // are named rejections retaining live state. save_state
  // uses the core atomic write helper. This does not
  // replace carrier delivery evidence (READY NONE).
  static constexpr std::uint32_t kStateMagic = 0x57465243u;  // "WFRC"
  static constexpr std::uint32_t kStateVersion = 1;
  std::vector<std::uint8_t> serialize_state() const;
  Status restore_state(const std::vector<std::uint8_t>& bytes);
  Status save_state(const std::string& path) const;
  Status load_state(const std::string& path);

 private:
  RacingSession(const VehicleTuning& tuning, const Track& track)
      : vehicle_(tuning), track_(track), lap_(track) {}
  Vehicle vehicle_;
  Track track_;
  LapTimer lap_;
  std::uint64_t steps_ = 0;
};

}  // namespace wf::framework
