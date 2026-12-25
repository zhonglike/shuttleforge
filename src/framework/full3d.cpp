// full_3d runtime carrier (B12-01). See header.
#include "weftforge/framework/full3d.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iterator>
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
constexpr double kPitchLimit = 1.45;
}  // namespace

Status Full3dConfig::validate() const {
  if (!finite(move_speed) || move_speed <= 0.0)
    return bad("full3d move_speed must be > 0");
  if (!finite(gravity) || gravity <= 0.0)
    return bad("full3d gravity must be > 0");
  if (!finite(jump_velocity) || jump_velocity <= 0.0)
    return bad("full3d jump_velocity must be > 0");
  if (!finite(interact_radius) || interact_radius <= 0.0)
    return bad("full3d interact_radius must be > 0");
  if (!finite(exit_radius) || exit_radius <= 0.0)
    return bad("full3d exit_radius must be > 0");
  if (!finite(time_limit_s) || time_limit_s <= 0.0)
    return bad("full3d time_limit_s must be > 0");
  if (!finite(hazard_dps) || hazard_dps < 0.0)
    return bad("full3d hazard_dps must be >= 0");
  if (!finite(max_hp) || max_hp <= 0.0)
    return bad("full3d max_hp must be > 0");
  return ok_status();
}

Status Full3dAabb::validate() const {
  if (!finite(min_x) || !finite(min_y) || !finite(min_z) ||
      !finite(max_x) || !finite(max_y) || !finite(max_z) ||
      min_x >= max_x || min_y >= max_y || min_z >= max_z)
    return bad("full3d aabb invalid");
  return ok_status();
}

Status Full3dBeaconDesc::validate() const {
  if (!finite(x) || !finite(y) || !finite(z))
    return bad("full3d beacon position invalid");
  return ok_status();
}

Status Full3dLevelDesc::validate() const {
  if (auto s = config.validate(); !s) return s;
  if (beacons.empty()) return bad("full3d level has no beacons");
  for (const auto& b : beacons)
    if (auto s = b.validate(); !s) return s;
  for (const auto& o : obstacles)
    if (auto s = o.validate(); !s) return s;
  for (const auto& h : hazards)
    if (auto s = h.validate(); !s) return s;
  if (!finite(spawn_x) || !finite(spawn_y) || !finite(spawn_z) ||
      !finite(spawn_yaw) || !finite(exit_x) || !finite(exit_y) ||
      !finite(exit_z) || !finite(arena_half) || arena_half <= 0.0)
    return bad("full3d spawn/exit/arena invalid");
  return ok_status();
}

Full3dLevelDesc full3d_default_level() {
  Full3dLevelDesc desc;
  desc.spawn_yaw = 1.5707963267948966;  // face +X
  // Platform 1.0 m high; top beacon needs a jump.
  desc.obstacles = {{10.0, 0.0, -2.0, 14.0, 1.0, 2.0}};
  desc.hazards = {{16.0, 0.0, -1.0, 18.0, 2.0, 1.0}};
  desc.beacons = {{6.0, 1.0, 0.0}, {12.0, 2.0, 0.0}, {21.0, 1.0, 0.0}};
  return desc;
}

const char* to_string(Full3dPhase phase) {
  switch (phase) {
    case Full3dPhase::Playing: return "playing";
    case Full3dPhase::Won: return "won";
    case Full3dPhase::Lost: return "lost";
  }
  return "unknown";
}

void Full3dSession::reset_state() {
  beacon_collected_.assign(desc_.beacons.size(), false);
  px_ = desc_.spawn_x;
  py_ = desc_.spawn_y;
  pz_ = desc_.spawn_z;
  vy_ = 0.0;
  yaw_ = desc_.spawn_yaw;
  pitch_ = 0.0;
  hp_ = desc_.config.max_hp;
  elapsed_ = 0.0;
  grounded_ = true;
  phase_ = Full3dPhase::Playing;
  steps_ = 0;
  collected_ = 0;
}

Result<Full3dSession> Full3dSession::create(
    const Full3dLevelDesc& desc) {
  if (auto s = desc.validate(); !s) return s.error();
  Full3dSession session;
  session.desc_ = desc;
  session.reset_state();
  return session;
}

Status Full3dSession::restart() {
  reset_state();
  return ok_status();
}

double Full3dSession::support_height(double x, double z) const {
  double ground = 0.0;
  for (const auto& o : desc_.obstacles) {
    if (x >= o.min_x && x <= o.max_x && z >= o.min_z &&
        z <= o.max_z && o.max_y <= py_ + 0.35)
      ground = std::max(ground, o.max_y);
  }
  return ground;
}

double Full3dSession::overlap_depth(double x, double z) const {
  // Penetration depth into radius-expanded obstacles at
  // current feet height; 0 when outside. Axis moves are
  // allowed only when they do not increase depth, so a
  // player who lands inside the expansion margin beside
  // a platform can escape but cannot tunnel inward.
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

Status Full3dSession::frame(const Full3dInput& input) {
  if (!finite(input.move_x) || !finite(input.move_z) ||
      input.move_x * input.move_x + input.move_z * input.move_z >
          1.0001 ||
      !finite(input.look_yaw_delta) ||
      !finite(input.look_pitch_delta) ||
      std::abs(input.look_yaw_delta) > 1.0 ||
      std::abs(input.look_pitch_delta) > 1.0)
    return bad("full3d input invalid");
  if (phase_ != Full3dPhase::Playing) return ok_status();
  const Full3dConfig& cfg = desc_.config;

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

  if (input.interact) {
    for (std::size_t i = 0; i < desc_.beacons.size(); ++i) {
      if (beacon_collected_[i]) continue;
      const auto& b = desc_.beacons[i];
      const double dx = b.x - px_, dy = b.y - (py_ + 1.0),
                   dz = b.z - pz_;
      if (dx * dx + dy * dy + dz * dz <=
          cfg.interact_radius * cfg.interact_radius) {
        beacon_collected_[i] = true;
        ++collected_;
      }
    }
  }

  for (const auto& h : desc_.hazards) {
    if (px_ >= h.min_x && px_ <= h.max_x && py_ >= h.min_y &&
        py_ <= h.max_y && pz_ >= h.min_z && pz_ <= h.max_z)
      hp_ -= cfg.hazard_dps * kDt;
  }

  elapsed_ += kDt;
  ++steps_;

  if (exit_open()) {
    const double dx = desc_.exit_x - px_,
                 dy = desc_.exit_y - (py_ + 1.0),
                 dz = desc_.exit_z - pz_;
    if (dx * dx + dy * dy + dz * dz <=
        cfg.exit_radius * cfg.exit_radius) {
      phase_ = Full3dPhase::Won;
      return ok_status();
    }
  }
  if (hp_ <= 0.0 || elapsed_ > cfg.time_limit_s)
    phase_ = Full3dPhase::Lost;
  return ok_status();
}

Status Full3dSession::apply_config_edit(const Full3dConfig& config) {
  if (auto s = config.validate(); !s) return s;
  desc_.config = config;
  return ok_status();
}

std::uint64_t Full3dSession::state_hash() const {
  std::ostringstream body;
  body << num(px_) << ' ' << num(py_) << ' ' << num(pz_) << ' '
       << num(vy_) << ' ' << num(yaw_) << ' ' << num(pitch_) << ' '
       << num(hp_) << ' ' << num(elapsed_) << ' ' << steps_ << ' '
       << collected_ << ' ' << static_cast<std::uint32_t>(phase_)
       << '\n';
  for (bool c : beacon_collected_) body << (c ? '1' : '0');
  body << '\n';
  return fnv1a(body.str());
}

std::string Full3dSession::serialize_save() const {
  std::ostringstream body;
  body << "wf-full3d-save v1\n";
  const Full3dConfig& c = desc_.config;
  body << "config " << num(c.move_speed) << ' ' << num(c.gravity)
       << ' ' << num(c.jump_velocity) << ' ' << num(c.interact_radius)
       << ' ' << num(c.exit_radius) << ' ' << num(c.time_limit_s)
       << ' ' << num(c.hazard_dps) << ' ' << num(c.max_hp) << "\n";
  body << "session " << num(px_) << ' ' << num(py_) << ' ' << num(pz_)
       << ' ' << num(vy_) << ' ' << num(yaw_) << ' ' << num(pitch_)
       << ' ' << num(hp_) << ' ' << num(elapsed_) << ' ' << steps_
       << ' ' << collected_ << ' '
       << static_cast<std::uint32_t>(phase_) << ' '
       << (grounded_ ? 1 : 0) << "\n";
  body << "beacons";
  for (bool col : beacon_collected_) body << ' ' << (col ? 1 : 0);
  body << "\n";
  const std::string text = body.str();
  std::ostringstream out;
  out << text << "checksum " << fnv1a(text) << "\n";
  return out.str();
}

Status Full3dSession::load_save(const std::string& text) {
  const std::string marker = "\nchecksum ";
  const std::size_t pos = text.rfind(marker);
  if (pos == std::string::npos)
    return make_error(ErrorCode::ParseError,
                      "full3d save checksum missing");
  const std::string body = text.substr(0, pos + 1);
  std::uint64_t stored = 0;
  {
    std::istringstream tail(text.substr(pos + marker.size()));
    std::string extra;
    if (!(tail >> stored) || (tail >> extra))
      return make_error(ErrorCode::ParseError,
                        "full3d save checksum malformed");
  }
  if (stored != fnv1a(body))
    return make_error(ErrorCode::ChecksumMismatch,
                      "full3d save checksum mismatch");

  auto created = Full3dSession::create(desc_);
  if (!created.ok()) return created.error();
  Full3dSession candidate = created.value();
  std::istringstream in(body);
  std::string line;
  if (!std::getline(in, line) || line != "wf-full3d-save v1")
    return make_error(ErrorCode::ParseError,
                      "full3d save header/version mismatch");
  bool saw_session = false, saw_beacons = false;
  while (std::getline(in, line)) {
    std::istringstream ls(line);
    std::string kind;
    ls >> kind;
    if (kind == "config") {
      Full3dConfig c;
      if (!(ls >> c.move_speed >> c.gravity >> c.jump_velocity >>
            c.interact_radius >> c.exit_radius >> c.time_limit_s >>
            c.hazard_dps >> c.max_hp))
        return make_error(ErrorCode::ParseError,
                          "full3d save config malformed");
      if (auto s = c.validate(); !s) return s;
      candidate.desc_.config = c;
    } else if (kind == "session") {
      std::uint32_t phase = 0;
      int grounded = 0;
      if (!(ls >> candidate.px_ >> candidate.py_ >> candidate.pz_ >>
            candidate.vy_ >> candidate.yaw_ >> candidate.pitch_ >>
            candidate.hp_ >> candidate.elapsed_ >> candidate.steps_ >>
            candidate.collected_ >> phase >> grounded) ||
          phase > 2 || !finite(candidate.px_) ||
          !finite(candidate.py_) || !finite(candidate.pz_) ||
          !finite(candidate.hp_) || candidate.collected_ < 0 ||
          candidate.collected_ > candidate.beacon_total())
        return make_error(ErrorCode::ParseError,
                          "full3d save session malformed");
      candidate.phase_ = static_cast<Full3dPhase>(phase);
      candidate.grounded_ = grounded != 0;
      saw_session = true;
    } else if (kind == "beacons") {
      std::int64_t count = 0;
      for (std::size_t i = 0; i < candidate.beacon_collected_.size();
           ++i) {
        int v = 0;
        if (!(ls >> v) || (v != 0 && v != 1))
          return make_error(ErrorCode::ParseError,
                            "full3d save beacons malformed");
        candidate.beacon_collected_[i] = v != 0;
        count += v;
      }
      if (count != candidate.collected_)
        return make_error(ErrorCode::ParseError,
                          "full3d save beacon count mismatch");
      saw_beacons = true;
    } else {
      return make_error(ErrorCode::ParseError,
                        "full3d save unknown line: " + line);
    }
  }
  if (!saw_session || !saw_beacons)
    return make_error(ErrorCode::ParseError, "full3d save incomplete");
  *this = candidate;
  return ok_status();
}

namespace {
// Bounded counts: a corrupt/hostile buffer must not force
// unbounded allocation before validation completes.
constexpr std::uint32_t kMaxStateItems = 4096;
void write_aabb(BinaryWriter& w, const Full3dAabb& a) {
  w.write_f64(a.min_x);
  w.write_f64(a.min_y);
  w.write_f64(a.min_z);
  w.write_f64(a.max_x);
  w.write_f64(a.max_y);
  w.write_f64(a.max_z);
}
Status read_aabb(BinaryReader& r, Full3dAabb* out) {
  double* fields[] = {&out->min_x, &out->min_y, &out->min_z,
                      &out->max_x, &out->max_y, &out->max_z};
  for (double* f : fields) {
    auto got = r.read_f64();
    if (!got) return got.error();
    *f = got.value();
  }
  return out->validate();
}
Status read_f64_field(BinaryReader& r, double* out, const char* name) {
  auto got = r.read_f64();
  if (!got) return got.error();
  if (!finite(got.value()))
    return bad((std::string("full3d state invalid: ") + name).c_str());
  *out = got.value();
  return ok_status();
}
}  // namespace

std::vector<std::uint8_t> Full3dSession::serialize_state() const {
  BinaryWriter w;
  w.write_header(kStateMagic, kStateVersion);
  const Full3dConfig& c = desc_.config;
  for (double v : {c.move_speed, c.gravity, c.jump_velocity,
                   c.interact_radius, c.exit_radius, c.time_limit_s,
                   c.hazard_dps, c.max_hp})
    w.write_f64(v);
  w.write_u32(static_cast<std::uint32_t>(desc_.obstacles.size()));
  for (const auto& o : desc_.obstacles) write_aabb(w, o);
  w.write_u32(static_cast<std::uint32_t>(desc_.hazards.size()));
  for (const auto& h : desc_.hazards) write_aabb(w, h);
  w.write_u32(static_cast<std::uint32_t>(desc_.beacons.size()));
  for (const auto& b : desc_.beacons) {
    w.write_f64(b.x);
    w.write_f64(b.y);
    w.write_f64(b.z);
  }
  for (double v : {desc_.spawn_x, desc_.spawn_y, desc_.spawn_z,
                   desc_.spawn_yaw, desc_.exit_x, desc_.exit_y,
                   desc_.exit_z, desc_.arena_half})
    w.write_f64(v);
  for (double v : {px_, py_, pz_, vy_, yaw_, pitch_, hp_, elapsed_})
    w.write_f64(v);
  w.write_u64(steps_);
  w.write_i64(collected_);
  w.write_u32(static_cast<std::uint32_t>(phase_));
  w.write_bool(grounded_);
  for (bool col : beacon_collected_) w.write_bool(col);
  w.finalize_with_crc();
  return w.bytes();
}

Status Full3dSession::restore_state(
    const std::vector<std::uint8_t>& bytes) {
  BinaryReader r(bytes);
  if (auto s = r.verify_crc(); !s) return s;
  auto header = r.read_header(kStateMagic, kStateVersion, kStateVersion);
  if (!header) return header.error();
  // Parse into a candidate; commit only on full success so
  // any rejection retains the live session untouched.
  Full3dLevelDesc desc;
  double* cfg_fields[] = {&desc.config.move_speed, &desc.config.gravity,
                          &desc.config.jump_velocity,
                          &desc.config.interact_radius,
                          &desc.config.exit_radius,
                          &desc.config.time_limit_s,
                          &desc.config.hazard_dps, &desc.config.max_hp};
  const char* cfg_names[] = {"move_speed", "gravity", "jump_velocity",
                             "interact_radius", "exit_radius",
                             "time_limit_s", "hazard_dps", "max_hp"};
  for (std::size_t i = 0; i < 8; ++i)
    if (auto s = read_f64_field(r, cfg_fields[i], cfg_names[i]); !s)
      return s;
  auto read_aabbs = [&](std::vector<Full3dAabb>* out,
                        const char* name) -> Status {
    auto count = r.read_u32();
    if (!count) return count.error();
    if (count.value() > kMaxStateItems)
      return bad((std::string("full3d state count too large: ") + name)
                     .c_str());
    out->resize(count.value());
    for (auto& a : *out)
      if (auto s = read_aabb(r, &a); !s) return s;
    return ok_status();
  };
  if (auto s = read_aabbs(&desc.obstacles, "obstacles"); !s) return s;
  if (auto s = read_aabbs(&desc.hazards, "hazards"); !s) return s;
  {
    auto count = r.read_u32();
    if (!count) return count.error();
    if (count.value() == 0 || count.value() > kMaxStateItems)
      return bad("full3d state beacon count invalid");
    desc.beacons.resize(count.value());
    for (auto& b : desc.beacons) {
      if (auto s = read_f64_field(r, &b.x, "beacon.x"); !s) return s;
      if (auto s = read_f64_field(r, &b.y, "beacon.y"); !s) return s;
      if (auto s = read_f64_field(r, &b.z, "beacon.z"); !s) return s;
    }
  }
  double* desc_fields[] = {&desc.spawn_x, &desc.spawn_y, &desc.spawn_z,
                           &desc.spawn_yaw, &desc.exit_x, &desc.exit_y,
                           &desc.exit_z, &desc.arena_half};
  const char* desc_names[] = {"spawn_x", "spawn_y", "spawn_z",
                              "spawn_yaw", "exit_x", "exit_y",
                              "exit_z", "arena_half"};
  for (std::size_t i = 0; i < 8; ++i)
    if (auto s = read_f64_field(r, desc_fields[i], desc_names[i]); !s)
      return s;
  if (auto s = desc.validate(); !s) return s;

  double px, py, pz, vy, yaw, pitch, hp, elapsed;
  double* session_fields[] = {&px, &py, &pz, &vy,
                              &yaw, &pitch, &hp, &elapsed};
  const char* session_names[] = {"px", "py", "pz", "vy",
                                 "yaw", "pitch", "hp", "elapsed"};
  for (std::size_t i = 0; i < 8; ++i)
    if (auto s = read_f64_field(r, session_fields[i], session_names[i]);
        !s)
      return s;
  if (std::abs(px) > desc.arena_half || std::abs(pz) > desc.arena_half)
    return bad("full3d state position outside arena");
  if (pitch < -kPitchLimit || pitch > kPitchLimit)
    return bad("full3d state pitch out of range");
  if (hp > desc.config.max_hp)
    return bad("full3d state hp above max");
  if (elapsed < 0.0) return bad("full3d state elapsed negative");
  auto steps = r.read_u64();
  if (!steps) return steps.error();
  auto collected = r.read_i64();
  if (!collected) return collected.error();
  if (collected.value() < 0 ||
      collected.value() >
          static_cast<std::int64_t>(desc.beacons.size()))
    return bad("full3d state collected out of range");
  auto phase = r.read_u32();
  if (!phase) return phase.error();
  if (phase.value() > 2) return bad("full3d state phase unknown");
  auto grounded = r.read_bool();
  if (!grounded) return grounded.error();
  std::vector<bool> beacon_collected(desc.beacons.size(), false);
  std::int64_t flag_count = 0;
  for (std::size_t i = 0; i < beacon_collected.size(); ++i) {
    auto flag = r.read_bool();
    if (!flag) return flag.error();
    beacon_collected[i] = flag.value();
    flag_count += flag.value() ? 1 : 0;
  }
  if (flag_count != collected.value())
    return bad("full3d state beacon count mismatch");
  if (!r.at_end()) return bad("full3d state trailing bytes");

  desc_ = std::move(desc);
  beacon_collected_ = std::move(beacon_collected);
  px_ = px;
  py_ = py;
  pz_ = pz;
  vy_ = vy;
  yaw_ = yaw;
  pitch_ = pitch;
  hp_ = hp;
  elapsed_ = elapsed;
  steps_ = steps.value();
  collected_ = collected.value();
  phase_ = static_cast<Full3dPhase>(phase.value());
  grounded_ = grounded.value();
  return ok_status();
}

// Atomic write/read via the core helper (dedup
// 2026-12-17: temp+fsync+rename and read live in
// wf::fs, shared by all session persistence).
Status Full3dSession::save_state(const std::string& path) const {
  if (path.empty()) return bad("full3d state path empty");
  return fs::write_binary_file_atomic(path, serialize_state());
}

Status Full3dSession::load_state(const std::string& path) {
  auto bytes = fs::read_binary_file(path);
  if (!bytes) return bytes.error();
  return restore_state(bytes.value());
}

std::string Full3dSession::evidence_summary() const {
  std::ostringstream out;
  out << "full3d carrier phase=" << to_string(phase_)
      << " steps=" << steps_ << " beacons=" << collected_ << "/"
      << beacon_total() << " hp=" << num(hp_)
      << " pos=(" << num(px_) << "," << num(py_) << "," << num(pz_)
      << ")"
      << " state_hash=" << state_hash();
  return out.str();
}

}  // namespace wf::framework
