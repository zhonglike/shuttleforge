// fps_tps runtime carrier (B14-01/02/03). See header.
#include "weftforge/framework/fpstps.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <sstream>

#include "weftforge/core/filesystem.h"
#include "weftforge/core/serialization.h"

namespace wf::framework {
namespace {
bool finite(double v) { return std::isfinite(v); }
Status bad(const char* m) {
  return make_error(ErrorCode::InvalidArgument, m);
}
std::uint64_t fnv1a(const std::string& s) {
  std::uint64_t h = 1469598103934665603ull;
  for (unsigned char c : s) {
    h ^= c;
    h *= 1099511628211ull;
  }
  return h;
}
std::string num(double v) {
  char buf[40];
  std::snprintf(buf, sizeof(buf), "%.17g", v);
  return buf;
}
constexpr double kDt = 1.0 / 60.0;
constexpr double kPlayerRadius = 0.3;
constexpr double kPlayerHeight = 1.8;
constexpr double kEyeHeight = 1.6;
constexpr double kPitchLimit = 1.45;
constexpr double kCameraMinDistance = 0.5;
constexpr double kCameraSkin = 0.2;
}  // namespace

Status FpsTpsConfig::validate() const {
  if (!finite(move_speed) || move_speed <= 0.0)
    return bad("fpstps move_speed must be > 0");
  if (!finite(gravity) || gravity <= 0.0)
    return bad("fpstps gravity must be > 0");
  if (!finite(jump_velocity) || jump_velocity <= 0.0)
    return bad("fpstps jump_velocity must be > 0");
  if (!finite(weapon_damage) || weapon_damage <= 0.0)
    return bad("fpstps weapon_damage must be > 0");
  if (!finite(weapon_range) || weapon_range <= 0.0)
    return bad("fpstps weapon_range must be > 0");
  if (!finite(fire_cooldown_s) || fire_cooldown_s < 0.0)
    return bad("fpstps fire_cooldown_s must be >= 0");
  if (!finite(camera_distance) || camera_distance <= 0.0)
    return bad("fpstps camera_distance must be > 0");
  if (!finite(interact_radius) || interact_radius <= 0.0)
    return bad("fpstps interact_radius must be > 0");
  if (!finite(exit_radius) || exit_radius <= 0.0)
    return bad("fpstps exit_radius must be > 0");
  if (!finite(time_limit_s) || time_limit_s <= 0.0)
    return bad("fpstps time_limit_s must be > 0");
  if (!finite(max_hp) || max_hp <= 0.0)
    return bad("fpstps max_hp must be > 0");
  return ok_status();
}

Status FpsTpsAabb::validate() const {
  if (!finite(min_x) || !finite(min_y) || !finite(min_z) ||
      !finite(max_x) || !finite(max_y) || !finite(max_z) ||
      min_x >= max_x || min_y >= max_y || min_z >= max_z)
    return bad("fpstps aabb invalid");
  return ok_status();
}

Status FpsTpsTargetDesc::validate() const {
  if (!finite(x) || !finite(y) || !finite(z) || !finite(radius) ||
      radius <= 0.0 || !finite(hp) || hp <= 0.0)
    return bad("fpstps target invalid");
  return ok_status();
}

Status FpsTpsSwitchDesc::validate() const {
  if (!finite(x) || !finite(y) || !finite(z))
    return bad("fpstps switch position invalid");
  return ok_status();
}

Status FpsTpsLevelDesc::validate() const {
  if (auto s = config.validate(); !s) return s;
  if (targets.empty()) return bad("fpstps level has no targets");
  for (const auto& o : obstacles)
    if (auto s = o.validate(); !s) return s;
  for (const auto& t : targets)
    if (auto s = t.validate(); !s) return s;
  for (const auto& w : switches)
    if (auto s = w.validate(); !s) return s;
  if (!finite(spawn_x) || !finite(spawn_y) || !finite(spawn_z) ||
      !finite(spawn_yaw) || !finite(exit_x) || !finite(exit_y) ||
      !finite(exit_z) || !finite(arena_half) || arena_half <= 0.0)
    return bad("fpstps spawn/exit/arena invalid");
  return ok_status();
}

FpsTpsLevelDesc fpstps_default_level() {
  FpsTpsLevelDesc desc;
  desc.spawn_yaw = 1.5707963267948966;  // face +X
  // Wall behind spawn: third-person camera pull-in.
  // Low cover block mid-range off the exit path
  // (below eye line, does not block targets).
  desc.obstacles = {{-2.0, 0.0, -3.0, -1.5, 3.0, 3.0},
                    {14.0, 0.0, 1.5, 15.0, 1.0, 3.5}};
  desc.targets = {{10.0, 1.6, 0.0, 0.6, 50.0},
                  {18.0, 1.6, 3.0, 0.6, 50.0}};
  desc.switches = {{6.0, 1.0, 0.0}};
  return desc;
}

const char* to_string(FpsTpsPhase phase) {
  switch (phase) {
    case FpsTpsPhase::Playing: return "playing";
    case FpsTpsPhase::Won: return "won";
    case FpsTpsPhase::Lost: return "lost";
  }
  return "unknown";
}

const char* to_string(FpsTpsCameraMode mode) {
  switch (mode) {
    case FpsTpsCameraMode::FirstPerson: return "first";
    case FpsTpsCameraMode::ThirdPerson: return "third";
  }
  return "unknown";
}

void FpsTpsSession::reset_state() {
  target_hp_.clear();
  for (const auto& t : desc_.targets) target_hp_.push_back(t.hp);
  switch_on_.assign(desc_.switches.size(), false);
  px_ = desc_.spawn_x;
  py_ = desc_.spawn_y;
  pz_ = desc_.spawn_z;
  vy_ = 0.0;
  yaw_ = desc_.spawn_yaw;
  pitch_ = 0.0;
  hp_ = desc_.config.max_hp;
  elapsed_ = 0.0;
  cooldown_ = 0.0;
  grounded_ = true;
  paused_ = false;
  camera_mode_ = FpsTpsCameraMode::FirstPerson;
  phase_ = FpsTpsPhase::Playing;
  steps_ = 0;
  shots_ = 0;
  hits_ = 0;
  targets_down_ = 0;
  switches_on_ = 0;
}

Result<FpsTpsSession> FpsTpsSession::create(
    const FpsTpsLevelDesc& desc) {
  if (auto s = desc.validate(); !s) return s.error();
  FpsTpsSession session;
  session.desc_ = desc;
  session.reset_state();
  return session;
}

Status FpsTpsSession::restart() {
  reset_state();
  return ok_status();
}

double FpsTpsSession::support_height(double x, double z) const {
  double ground = 0.0;
  for (const auto& o : desc_.obstacles) {
    if (x >= o.min_x && x <= o.max_x && z >= o.min_z &&
        z <= o.max_z && o.max_y <= py_ + 0.35)
      ground = std::max(ground, o.max_y);
  }
  return ground;
}

double FpsTpsSession::overlap_depth(double x, double z) const {
  double depth = 0.0;
  for (const auto& o : desc_.obstacles) {
    if (py_ >= o.max_y - 0.01 || py_ + kPlayerHeight <= o.min_y)
      continue;
    const double dx = std::min(x - (o.min_x - kPlayerRadius),
                               (o.max_x + kPlayerRadius) - x);
    const double dz = std::min(z - (o.min_z - kPlayerRadius),
                               (o.max_z + kPlayerRadius) - z);
    if (dx > 0.0 && dz > 0.0) depth = std::max(depth, std::min(dx, dz));
  }
  return depth;
}

void FpsTpsSession::look_dir(double& dx, double& dy,
                             double& dz) const {
  const double cp = std::cos(pitch_);
  dx = std::sin(yaw_) * cp;
  dy = std::sin(pitch_);
  dz = std::cos(yaw_) * cp;
}

double FpsTpsSession::ray_obstacle_hit(double ox, double oy, double oz,
                                       double dx, double dy,
                                       double dz) const {
  double best = -1.0;
  for (const auto& o : desc_.obstacles) {
    const double lo[3] = {o.min_x, o.min_y, o.min_z};
    const double hi[3] = {o.max_x, o.max_y, o.max_z};
    const double org[3] = {ox, oy, oz};
    const double dir[3] = {dx, dy, dz};
    double tmin = 0.0;
    double tmax = std::numeric_limits<double>::infinity();
    bool hit = true;
    for (int axis = 0; axis < 3; ++axis) {
      if (std::abs(dir[axis]) < 1e-12) {
        if (org[axis] < lo[axis] || org[axis] > hi[axis]) {
          hit = false;
          break;
        }
      } else {
        double t1 = (lo[axis] - org[axis]) / dir[axis];
        double t2 = (hi[axis] - org[axis]) / dir[axis];
        if (t1 > t2) std::swap(t1, t2);
        tmin = std::max(tmin, t1);
        tmax = std::min(tmax, t2);
        if (tmin > tmax) {
          hit = false;
          break;
        }
      }
    }
    if (hit && tmax > 0.0 && (best < 0.0 || tmin < best)) best = tmin;
  }
  return best;
}

double FpsTpsSession::camera_distance_actual() const {
  if (camera_mode_ == FpsTpsCameraMode::FirstPerson) return 0.0;
  double dx, dy, dz;
  look_dir(dx, dy, dz);
  const double eye_y = py_ + kEyeHeight;
  const double hit =
      ray_obstacle_hit(px_, eye_y, pz_, -dx, -dy, -dz);
  double dist = desc_.config.camera_distance;
  if (hit >= 0.0) dist = std::min(dist, hit - kCameraSkin);
  return std::max(kCameraMinDistance, dist);
}

double FpsTpsSession::camera_x() const {
  double dx, dy, dz;
  look_dir(dx, dy, dz);
  return px_ - dx * camera_distance_actual();
}
double FpsTpsSession::camera_y() const {
  double dx, dy, dz;
  look_dir(dx, dy, dz);
  return py_ + kEyeHeight - dy * camera_distance_actual();
}
double FpsTpsSession::camera_z() const {
  double dx, dy, dz;
  look_dir(dx, dy, dz);
  return pz_ - dz * camera_distance_actual();
}

void FpsTpsSession::fire_weapon() {
  const FpsTpsConfig& cfg = desc_.config;
  ++shots_;
  cooldown_ = cfg.fire_cooldown_s;
  double dx, dy, dz;
  look_dir(dx, dy, dz);
  const double ox = px_, oy = py_ + kEyeHeight, oz = pz_;
  const double wall = ray_obstacle_hit(ox, oy, oz, dx, dy, dz);
  double best_t = cfg.weapon_range;
  std::size_t best_i = desc_.targets.size();
  for (std::size_t i = 0; i < desc_.targets.size(); ++i) {
    if (target_hp_[i] <= 0.0) continue;
    const auto& t = desc_.targets[i];
    const double cx = t.x - ox, cy = t.y - oy, cz = t.z - oz;
    const double along = cx * dx + cy * dy + cz * dz;
    if (along <= 0.0) continue;
    const double d2 = cx * cx + cy * cy + cz * cz - along * along;
    if (d2 > t.radius * t.radius) continue;
    const double t_hit =
        along - std::sqrt(t.radius * t.radius - d2);
    if (t_hit < best_t) {
      best_t = t_hit;
      best_i = i;
    }
  }
  if (best_i == desc_.targets.size()) return;      // miss
  if (wall >= 0.0 && wall < best_t) return;        // occluded
  ++hits_;
  target_hp_[best_i] -= cfg.weapon_damage;
  if (target_hp_[best_i] <= 0.0) ++targets_down_;
}

Status FpsTpsSession::frame(const FpsTpsInput& input) {
  if (!finite(input.move_x) || !finite(input.move_z) ||
      input.move_x * input.move_x + input.move_z * input.move_z >
          1.0001 ||
      !finite(input.look_yaw_delta) ||
      !finite(input.look_pitch_delta) ||
      std::abs(input.look_yaw_delta) > 1.0 ||
      std::abs(input.look_pitch_delta) > 1.0)
    return bad("fpstps input invalid");
  if (phase_ != FpsTpsPhase::Playing) return ok_status();
  // ESC menu pause contract.
  if (input.pause_toggle) {
    paused_ = !paused_;
    return ok_status();
  }
  if (paused_) return ok_status();  // inert while paused
  const FpsTpsConfig& cfg = desc_.config;

  if (input.toggle_camera) {
    camera_mode_ = camera_mode_ == FpsTpsCameraMode::FirstPerson
                       ? FpsTpsCameraMode::ThirdPerson
                       : FpsTpsCameraMode::FirstPerson;
  }
  yaw_ += input.look_yaw_delta;
  pitch_ = std::max(-kPitchLimit,
                    std::min(kPitchLimit, pitch_ + input.look_pitch_delta));

  const double fx = std::sin(yaw_), fz = std::cos(yaw_);
  const double rx = std::cos(yaw_), rz = -std::sin(yaw_);
  const double wx = rx * input.move_x + fx * input.move_z;
  const double wz = rz * input.move_x + fz * input.move_z;
  const double nx = px_ + wx * cfg.move_speed * kDt;
  if (overlap_depth(nx, pz_) <= overlap_depth(px_, pz_) + 1e-9)
    px_ = nx;
  const double nz = pz_ + wz * cfg.move_speed * kDt;
  if (overlap_depth(px_, nz) <= overlap_depth(px_, pz_) + 1e-9)
    pz_ = nz;
  const double a = desc_.arena_half;
  px_ = std::max(-a, std::min(a, px_));
  pz_ = std::max(-a, std::min(a, pz_));

  if (input.jump && grounded_) {
    vy_ = cfg.jump_velocity;
    grounded_ = false;
  }
  vy_ -= cfg.gravity * kDt;
  py_ += vy_ * kDt;
  const double ground = support_height(px_, pz_);
  if (py_ <= ground) {
    py_ = ground;
    vy_ = 0.0;
    grounded_ = true;
  } else {
    grounded_ = false;
  }

  cooldown_ = std::max(0.0, cooldown_ - kDt);
  if (input.fire && cooldown_ <= 0.0) fire_weapon();

  if (input.interact) {
    for (std::size_t i = 0; i < desc_.switches.size(); ++i) {
      if (switch_on_[i]) continue;
      const auto& w = desc_.switches[i];
      const double dx = w.x - px_, dy = w.y - (py_ + 1.0),
                   dz = w.z - pz_;
      if (dx * dx + dy * dy + dz * dz <=
          cfg.interact_radius * cfg.interact_radius) {
        switch_on_[i] = true;
        ++switches_on_;
      }
    }
  }

  elapsed_ += kDt;
  ++steps_;

  if (exit_open()) {
    const double dx = desc_.exit_x - px_,
                 dy = desc_.exit_y - (py_ + 1.0),
                 dz = desc_.exit_z - pz_;
    if (dx * dx + dy * dy + dz * dz <=
        cfg.exit_radius * cfg.exit_radius) {
      phase_ = FpsTpsPhase::Won;
      return ok_status();
    }
  }
  if (hp_ <= 0.0 || elapsed_ > cfg.time_limit_s)
    phase_ = FpsTpsPhase::Lost;
  return ok_status();
}

Status FpsTpsSession::apply_config_edit(const FpsTpsConfig& config) {
  if (auto s = config.validate(); !s) return s;
  desc_.config = config;
  return ok_status();
}

std::uint64_t FpsTpsSession::state_hash() const {
  std::ostringstream body;
  body << num(px_) << ' ' << num(py_) << ' ' << num(pz_) << ' '
       << num(vy_) << ' ' << num(yaw_) << ' ' << num(pitch_) << ' '
       << num(hp_) << ' ' << num(elapsed_) << ' ' << num(cooldown_)
       << ' ' << steps_ << ' ' << shots_ << ' ' << hits_ << ' '
       << targets_down_ << ' ' << switches_on_ << ' '
       << static_cast<std::uint32_t>(phase_) << ' '
       << static_cast<std::uint32_t>(camera_mode_) << ' '
       << (paused_ ? 1 : 0) << '\n';
  for (double h : target_hp_) body << num(h) << ' ';
  body << '\n';
  for (bool on : switch_on_) body << (on ? '1' : '0');
  body << '\n';
  return fnv1a(body.str());
}

std::string FpsTpsSession::serialize_save() const {
  std::ostringstream body;
  body << "wf-fpstps-save v1\n";
  const FpsTpsConfig& c = desc_.config;
  body << "config " << num(c.move_speed) << ' ' << num(c.gravity)
       << ' ' << num(c.jump_velocity) << ' ' << num(c.weapon_damage)
       << ' ' << num(c.weapon_range) << ' ' << num(c.fire_cooldown_s)
       << ' ' << num(c.camera_distance) << ' '
       << num(c.interact_radius) << ' ' << num(c.exit_radius) << ' '
       << num(c.time_limit_s) << ' ' << num(c.max_hp) << "\n";
  body << "session " << num(px_) << ' ' << num(py_) << ' ' << num(pz_)
       << ' ' << num(vy_) << ' ' << num(yaw_) << ' ' << num(pitch_)
       << ' ' << num(hp_) << ' ' << num(elapsed_) << ' '
       << num(cooldown_) << ' ' << steps_ << ' ' << shots_ << ' '
       << hits_ << ' ' << targets_down_ << ' ' << switches_on_ << ' '
       << static_cast<std::uint32_t>(phase_) << ' '
       << static_cast<std::uint32_t>(camera_mode_) << ' '
       << (paused_ ? 1 : 0) << ' ' << (grounded_ ? 1 : 0) << "\n";
  body << "targets";
  for (double h : target_hp_) body << ' ' << num(h);
  body << "\nswitches";
  for (bool on : switch_on_) body << ' ' << (on ? 1 : 0);
  body << "\n";
  const std::string text = body.str();
  std::ostringstream out;
  out << text << "checksum " << fnv1a(text) << "\n";
  return out.str();
}

Status FpsTpsSession::load_save(const std::string& text) {
  const std::string marker = "\nchecksum ";
  const std::size_t pos = text.rfind(marker);
  if (pos == std::string::npos)
    return make_error(ErrorCode::ParseError,
                      "fpstps save checksum missing");
  const std::string body = text.substr(0, pos + 1);
  std::uint64_t stored = 0;
  {
    std::istringstream tail(text.substr(pos + marker.size()));
    std::string extra;
    if (!(tail >> stored) || (tail >> extra))
      return make_error(ErrorCode::ParseError,
                        "fpstps save checksum malformed");
  }
  if (stored != fnv1a(body))
    return make_error(ErrorCode::ChecksumMismatch,
                      "fpstps save checksum mismatch");
  auto created = FpsTpsSession::create(desc_);
  if (!created.ok()) return created.error();
  FpsTpsSession candidate = created.value();
  std::istringstream in(body);
  std::string line;
  if (!std::getline(in, line) || line != "wf-fpstps-save v1")
    return make_error(ErrorCode::ParseError,
                      "fpstps save header/version mismatch");
  bool saw_session = false, saw_targets = false, saw_switches = false;
  while (std::getline(in, line)) {
    std::istringstream ls(line);
    std::string kind;
    ls >> kind;
    if (kind == "config") {
      FpsTpsConfig c;
      if (!(ls >> c.move_speed >> c.gravity >> c.jump_velocity >>
            c.weapon_damage >> c.weapon_range >> c.fire_cooldown_s >>
            c.camera_distance >> c.interact_radius >> c.exit_radius >>
            c.time_limit_s >> c.max_hp))
        return make_error(ErrorCode::ParseError,
                          "fpstps save config malformed");
      if (auto s = c.validate(); !s) return s;
      candidate.desc_.config = c;
    } else if (kind == "session") {
      std::uint32_t phase = 0, camera = 0;
      int paused = 0, grounded = 0;
      if (!(ls >> candidate.px_ >> candidate.py_ >> candidate.pz_ >>
            candidate.vy_ >> candidate.yaw_ >> candidate.pitch_ >>
            candidate.hp_ >> candidate.elapsed_ >> candidate.cooldown_ >>
            candidate.steps_ >> candidate.shots_ >> candidate.hits_ >>
            candidate.targets_down_ >> candidate.switches_on_ >> phase >>
            camera >> paused >> grounded) ||
          phase > 2 || camera > 1 || !finite(candidate.px_) ||
          !finite(candidate.py_) || !finite(candidate.pz_) ||
          !finite(candidate.hp_) || candidate.targets_down_ < 0 ||
          candidate.targets_down_ > candidate.target_total() ||
          candidate.switches_on_ < 0 ||
          candidate.switches_on_ >
              static_cast<std::int64_t>(candidate.desc_.switches.size()))
        return make_error(ErrorCode::ParseError,
                          "fpstps save session malformed");
      candidate.phase_ = static_cast<FpsTpsPhase>(phase);
      candidate.camera_mode_ = static_cast<FpsTpsCameraMode>(camera);
      candidate.paused_ = paused != 0;
      candidate.grounded_ = grounded != 0;
      saw_session = true;
    } else if (kind == "targets") {
      std::int64_t down = 0;
      for (std::size_t i = 0; i < candidate.target_hp_.size(); ++i) {
        double h = 0.0;
        if (!(ls >> h) || !finite(h))
          return make_error(ErrorCode::ParseError,
                            "fpstps save targets malformed");
        candidate.target_hp_[i] = h;
        if (h <= 0.0) ++down;
      }
      if (down != candidate.targets_down_)
        return make_error(ErrorCode::ParseError,
                          "fpstps save target count mismatch");
      saw_targets = true;
    } else if (kind == "switches") {
      std::int64_t on = 0;
      for (std::size_t i = 0; i < candidate.switch_on_.size(); ++i) {
        int v = 0;
        if (!(ls >> v) || (v != 0 && v != 1))
          return make_error(ErrorCode::ParseError,
                            "fpstps save switches malformed");
        candidate.switch_on_[i] = v != 0;
        on += v;
      }
      if (on != candidate.switches_on_)
        return make_error(ErrorCode::ParseError,
                          "fpstps save switch count mismatch");
      saw_switches = true;
    } else {
      return make_error(ErrorCode::ParseError,
                        "fpstps save unknown line: " + line);
    }
  }
  if (!saw_session || !saw_targets || !saw_switches)
    return make_error(ErrorCode::ParseError, "fpstps save incomplete");
  *this = candidate;
  return ok_status();
}

namespace {
// Bounded counts: a corrupt/hostile buffer must not force
// unbounded allocation before validation completes.
constexpr std::uint32_t kMaxStateTargets = 1048576;
Status read_f64_field(BinaryReader& r, double* out, const char* name) {
  auto got = r.read_f64();
  if (!got) return got.error();
  if (!std::isfinite(got.value()))
    return make_error(ErrorCode::InvalidArgument,
                      std::string("fpstps state invalid: ") + name);
  *out = got.value();
  return ok_status();
}
}  // namespace

std::vector<std::uint8_t> FpsTpsSession::serialize_state() const {
  BinaryWriter w;
  w.write_header(kStateMagic, kStateVersion);
  const FpsTpsConfig& c = desc_.config;
  for (double v : {c.move_speed, c.gravity, c.jump_velocity,
                   c.weapon_damage, c.weapon_range, c.fire_cooldown_s,
                   c.camera_distance, c.interact_radius, c.exit_radius,
                   c.time_limit_s, c.max_hp})
    w.write_f64(v);
  for (double v : {px_, py_, pz_, vy_, yaw_, pitch_, hp_, elapsed_,
                   cooldown_})
    w.write_f64(v);
  w.write_u64(steps_);
  w.write_u64(shots_);
  w.write_u64(hits_);
  w.write_i64(targets_down_);
  w.write_i64(switches_on_);
  w.write_u32(static_cast<std::uint32_t>(phase_));
  w.write_u32(static_cast<std::uint32_t>(camera_mode_));
  w.write_bool(paused_);
  w.write_bool(grounded_);
  w.write_u32(static_cast<std::uint32_t>(target_hp_.size()));
  for (double h : target_hp_) w.write_f64(h);
  w.write_u32(static_cast<std::uint32_t>(switch_on_.size()));
  for (bool on : switch_on_) w.write_bool(on);
  w.finalize_with_crc();
  return w.bytes();
}

Status FpsTpsSession::restore_state(
    const std::vector<std::uint8_t>& bytes) {
  BinaryReader r(bytes);
  if (auto s = r.verify_crc(); !s) return s;
  auto header = r.read_header(kStateMagic, kStateVersion, kStateVersion);
  if (!header) return header.error();
  // Parse into a candidate; commit only on full success so
  // any rejection retains the live session untouched.
  auto created = FpsTpsSession::create(desc_);
  if (!created.ok()) return created.error();
  FpsTpsSession candidate = created.value();
  FpsTpsConfig& c = candidate.desc_.config;
  double* config_fields[] = {&c.move_speed,     &c.gravity,
                             &c.jump_velocity,  &c.weapon_damage,
                             &c.weapon_range,   &c.fire_cooldown_s,
                             &c.camera_distance, &c.interact_radius,
                             &c.exit_radius,    &c.time_limit_s,
                             &c.max_hp};
  const char* config_names[] = {"move_speed",     "gravity",
                                "jump_velocity",  "weapon_damage",
                                "weapon_range",   "fire_cooldown_s",
                                "camera_distance", "interact_radius",
                                "exit_radius",    "time_limit_s",
                                "max_hp"};
  for (std::size_t i = 0; i < 11; ++i)
    if (auto s = read_f64_field(r, config_fields[i], config_names[i]); !s)
      return s;
  if (auto s = c.validate(); !s) return s;
  double* session_fields[] = {&candidate.px_,      &candidate.py_,
                              &candidate.pz_,      &candidate.vy_,
                              &candidate.yaw_,     &candidate.pitch_,
                              &candidate.hp_,      &candidate.elapsed_,
                              &candidate.cooldown_};
  const char* session_names[] = {"px", "py", "pz", "vy", "yaw",
                                 "pitch", "hp", "elapsed", "cooldown"};
  for (std::size_t i = 0; i < 9; ++i)
    if (auto s = read_f64_field(r, session_fields[i], session_names[i]);
        !s)
      return s;
  auto steps = r.read_u64();
  if (!steps) return steps.error();
  auto shots = r.read_u64();
  if (!shots) return shots.error();
  auto hits = r.read_u64();
  if (!hits) return hits.error();
  auto targets_down = r.read_i64();
  if (!targets_down) return targets_down.error();
  auto switches_on = r.read_i64();
  if (!switches_on) return switches_on.error();
  auto phase = r.read_u32();
  if (!phase) return phase.error();
  auto camera = r.read_u32();
  if (!camera) return camera.error();
  auto paused = r.read_bool();
  if (!paused) return paused.error();
  auto grounded = r.read_bool();
  if (!grounded) return grounded.error();
  if (phase.value() > 2 || camera.value() > 1 ||
      targets_down.value() < 0 ||
      targets_down.value() > candidate.target_total() ||
      switches_on.value() < 0 ||
      switches_on.value() >
          static_cast<std::int64_t>(candidate.desc_.switches.size()))
    return make_error(ErrorCode::InvalidArgument,
                      "fpstps state session fields invalid");
  candidate.steps_ = steps.value();
  candidate.shots_ = shots.value();
  candidate.hits_ = hits.value();
  candidate.targets_down_ = targets_down.value();
  candidate.switches_on_ = switches_on.value();
  candidate.phase_ = static_cast<FpsTpsPhase>(phase.value());
  candidate.camera_mode_ =
      static_cast<FpsTpsCameraMode>(camera.value());
  candidate.paused_ = paused.value();
  candidate.grounded_ = grounded.value();
  auto target_count = r.read_u32();
  if (!target_count) return target_count.error();
  if (target_count.value() > kMaxStateTargets ||
      target_count.value() != candidate.target_hp_.size())
    return make_error(ErrorCode::InvalidArgument,
                      "fpstps state target count mismatch");
  std::int64_t down = 0;
  for (std::size_t i = 0; i < candidate.target_hp_.size(); ++i) {
    if (auto s = read_f64_field(r, &candidate.target_hp_[i],
                                "target_hp");
        !s)
      return s;
    if (candidate.target_hp_[i] <= 0.0) ++down;
  }
  if (down != candidate.targets_down_)
    return make_error(ErrorCode::InvalidArgument,
                      "fpstps state target count mismatch");
  auto switch_count = r.read_u32();
  if (!switch_count) return switch_count.error();
  if (switch_count.value() != candidate.switch_on_.size())
    return make_error(ErrorCode::InvalidArgument,
                      "fpstps state switch count mismatch");
  std::int64_t on = 0;
  for (std::size_t i = 0; i < candidate.switch_on_.size(); ++i) {
    auto flag = r.read_bool();
    if (!flag) return flag.error();
    candidate.switch_on_[i] = flag.value();
    on += flag.value() ? 1 : 0;
  }
  if (on != candidate.switches_on_)
    return make_error(ErrorCode::InvalidArgument,
                      "fpstps state switch count mismatch");
  if (!r.at_end())
    return make_error(ErrorCode::InvalidArgument,
                      "fpstps state trailing bytes");
  *this = candidate;
  return ok_status();
}

Status FpsTpsSession::save_state(const std::string& path) const {
  if (path.empty())
    return make_error(ErrorCode::InvalidArgument,
                      "fpstps state path empty");
  return fs::write_binary_file_atomic(path, serialize_state());
}

Status FpsTpsSession::load_state(const std::string& path) {
  auto bytes = fs::read_binary_file(path);
  if (!bytes) return bytes.error();
  return restore_state(bytes.value());
}

std::string FpsTpsSession::evidence_summary() const {
  std::ostringstream out;
  out << "fpstps carrier phase=" << to_string(phase_)
      << " camera=" << to_string(camera_mode_)
      << " paused=" << (paused_ ? 1 : 0) << " steps=" << steps_
      << " targets=" << targets_down_ << "/" << target_total()
      << " switches=" << switches_on_ << "/"
      << desc_.switches.size() << " shots=" << shots_
      << " hits=" << hits_ << " hp=" << num(hp_) << " pos=("
      << num(px_) << "," << num(py_) << "," << num(pz_) << ")"
      << " state_hash=" << state_hash();
  return out.str();
}

}  // namespace wf::framework
