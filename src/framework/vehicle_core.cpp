#include "weftforge/framework/vehicle_core.h"
#include <cmath>
#include "weftforge/core/serialization.h"
namespace wf::framework {
namespace {
Status bad(const char* m) { return Error{ErrorCode::InvalidArgument, m}; }
constexpr std::uint32_t kMagic = 0x48564657u;  // "WFVH" LE
}  // namespace
Status VehicleInputExt::validate() const {
  if (auto s = base.validate(); !s) return s;
  if (!std::isfinite(pitch) || pitch < -1 || pitch > 1) return bad("pitch out of [-1,1]");
  if (!std::isfinite(lift) || lift < -1 || lift > 1) return bad("lift out of [-1,1]");
  return Status{};
}
Status VehicleCore::enter(std::uint64_t actor, double distance_m) {
  if (actor == 0) return bad("actor 0");
  if (s_.occupant != 0) return Error{ErrorCode::AlreadyExists, "vehicle occupied"};
  if (!std::isfinite(distance_m) || distance_m < 0 || distance_m > 3.0)
    return bad("enter distance > 3m");
  s_.occupant = actor; return Status{};
}
Status VehicleCore::exit_vehicle(std::uint64_t actor) {
  if (s_.occupant == 0 || s_.occupant != actor) return bad("not occupant");
  s_.occupant = 0; return Status{};
}
Status VehicleCore::step(const VehicleInputExt& in, double dt, double ground_y,
                         double water_y, double time_s) {
  if (auto s = in.validate(); !s) return s;
  if (!std::isfinite(dt) || dt <= 0 || dt > 0.1) return bad("dt out of (0,0.1]");
  if (s_.paused || s_.occupant == 0) return Status{};  // routed nowhere / frozen
  if (s_.medium == VehicleMedium::Land) {
    VehicleState ls; ls.x = s_.x; ls.z = s_.z; ls.heading_rad = s_.heading_rad;
    ls.vx = s_.vx; ls.vz = s_.vz; land_.reset_state(ls);
    auto r = land_.step(in.base, dt); if (!r) return r.error();
    const auto& o = land_.state();
    s_.x = o.x; s_.z = o.z; s_.heading_rad = o.heading_rad; s_.vx = o.vx; s_.vz = o.vz;
    s_.y = ground_y; s_.vy = 0;
  } else if (s_.medium == VehicleMedium::Water) {
    // 4 buoyancy points on static sine surface (NOT_VERIFIED placeholder).
    double surf = water_y + 0.05 * std::sin(time_s + s_.x * 0.1) * std::cos(s_.z * 0.1);
    double draft = 0.4;  // equilibrium submersion
    double buoy = 9.81 * ((surf - (s_.y - draft)) / draft);  // restoring accel
    s_.vy += (buoy - 9.81 * 0.0 - s_.vy * 1.5) * dt * 0.1;
    // equilibrium: y settles so surf-(y-draft)=0 => y=surf+draft... use spring to target
    double target = surf + 0.0;
    s_.vy += ((target - s_.y) * 4.0 - s_.vy * 2.0) * dt;
    s_.y += s_.vy * dt;
    double fwd = std::hypot(s_.vx, s_.vz);
    s_.heading_rad += in.base.steer * 0.5 * dt * (fwd > 0.1 ? 1.0 : 0.0);
    double thrust = (in.base.throttle * 6.0 - in.base.brake * 4.0);
    s_.vx += std::cos(s_.heading_rad) * thrust * dt - s_.vx * 0.4 * dt;
    s_.vz += std::sin(s_.heading_rad) * thrust * dt - s_.vz * 0.4 * dt;
    s_.x += s_.vx * dt; s_.z += s_.vz * dt;
  } else {  // Air arcade: lift ~ speed^2, pitch/lift inputs, stall named via vy drop
    double speed = std::hypot(s_.vx, s_.vz);
    double thrust = in.base.throttle * 20.0 - in.base.brake * 10.0;
    s_.heading_rad += in.base.steer * 0.8 * dt;
    s_.vx += std::cos(s_.heading_rad) * thrust * dt - s_.vx * 0.05 * dt;
    s_.vz += std::sin(s_.heading_rad) * thrust * dt - s_.vz * 0.05 * dt;
    double lift_acc = 0.02 * speed * speed + in.lift * 6.0 + in.pitch * 4.0;
    s_.vy += (lift_acc - 9.81) * dt; s_.vy *= (1.0 - 0.5 * dt);
    s_.x += s_.vx * dt; s_.z += s_.vz * dt; s_.y += s_.vy * dt;
    if (s_.y < ground_y) { s_.y = ground_y; if (s_.vy < 0) s_.vy = 0; }
  }
  return Status{};
}
void VehicleCore::camera_anchor(VehicleCameraMode m, double& cx, double& cy, double& cz) const {
  double back = m == VehicleCameraMode::Chase ? 8.0 : m == VehicleCameraMode::FreePhoto ? 20.0 : 0.0;
  double up = m == VehicleCameraMode::Cockpit ? 1.2 : 3.0;
  cx = s_.x - std::cos(s_.heading_rad) * back;
  cz = s_.z - std::sin(s_.heading_rad) * back;
  cy = s_.y + up;
}
std::vector<std::uint8_t> VehicleCore::serialize_save() const {
  BinaryWriter w; w.write_header(kMagic, 1);
  w.write_u64(s_.id); w.write_u8(static_cast<std::uint8_t>(s_.medium));
  for (double v : {s_.x, s_.y, s_.z, s_.heading_rad, s_.vx, s_.vy, s_.vz, s_.damage})
    w.write_f64(v);
  w.write_u64(s_.occupant); w.write_bool(s_.paused);
  w.finalize_with_crc(); return w.bytes();
}
Status VehicleCore::load_save(const std::vector<std::uint8_t>& bytes) {
  BinaryReader r(bytes);
  if (auto s = r.verify_crc(); !s) return s;
  auto h = r.read_header(kMagic, 1, 1); if (!h) return h.error();
  VehicleCoreState n;
  auto id = r.read_u64(); if (!id) return id.error(); n.id = id.value();
  auto med = r.read_u8(); if (!med) return med.error();
  if (med.value() > 2) return bad("unknown medium");
  n.medium = static_cast<VehicleMedium>(med.value());
  double* f[] = {&n.x, &n.y, &n.z, &n.heading_rad, &n.vx, &n.vy, &n.vz, &n.damage};
  for (double* p : f) { auto v = r.read_f64(); if (!v) return v.error(); *p = v.value(); }
  auto occ = r.read_u64(); if (!occ) return occ.error();n.occupant = occ.value();
  auto pa = r.read_bool(); if (!pa) return pa.error();n.paused = pa.value();
  if (!r.at_end()) return bad("trailing bytes");
  s_ = n; return Status{};
}
}  // namespace wf::framework
