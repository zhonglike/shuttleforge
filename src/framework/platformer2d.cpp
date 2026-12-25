// platformer_2d runtime carrier (B10-01). See header.
#include "weftforge/framework/platformer2d.h"

#include <cmath>
#include <cstdio>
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
}  // namespace

Status Platformer2dConfig::validate() const {
  if (!finite(gravity_y) || gravity_y >= 0.0)
    return bad("platformer2d gravity_y must be < 0");
  if (!finite(move_impulse) || move_impulse <= 0.0)
    return bad("platformer2d move_impulse must be > 0");
  if (!finite(jump_impulse) || jump_impulse <= 0.0)
    return bad("platformer2d jump_impulse must be > 0");
  if (!finite(goal_x) || !finite(goal_max_y) || !finite(kill_y))
    return bad("platformer2d goal/kill non-finite");
  if (kill_y >= goal_max_y)
    return bad("platformer2d kill_y must be < goal_max_y");
  return ok_status();
}

Status Platformer2dSolid::validate() const {
  if (!finite(x) || !finite(y) || !finite(half_x) || !finite(half_y) ||
      half_x <= 0.0 || half_y <= 0.0)
    return bad("platformer2d solid extents invalid");
  if (!finite(friction) || friction < 0.0)
    return bad("platformer2d solid friction invalid");
  return ok_status();
}

Status Platformer2dLevelDesc::validate() const {
  if (auto s = config.validate(); !s) return s;
  if (solids.empty()) return bad("platformer2d level has no solids");
  for (const auto& solid : solids)
    if (auto s = solid.validate(); !s) return s;
  if (!finite(spawn_x) || !finite(spawn_y) || !finite(player_radius) ||
      player_radius <= 0.0)
    return bad("platformer2d spawn/radius invalid");
  return ok_status();
}

Platformer2dLevelDesc platformer2d_default_level() {
  Platformer2dLevelDesc desc;
  Platformer2dSolid ground;
  ground.x = 12.0;
  ground.y = -0.5;
  ground.half_x = 12.0;
  ground.half_y = 0.5;
  Platformer2dSolid platform;
  platform.x = 10.0;
  platform.y = 1.5;
  platform.half_x = 2.0;
  platform.half_y = 0.5;
  desc.solids = {ground, platform};
  return desc;
}

const char* to_string(Platformer2dPhase phase) {
  switch (phase) {
    case Platformer2dPhase::Playing: return "playing";
    case Platformer2dPhase::Won: return "won";
    case Platformer2dPhase::Lost: return "lost";
  }
  return "unknown";
}

Result<Platformer2dSession> Platformer2dSession::create(
    const Platformer2dLevelDesc& desc) {
  if (auto s = desc.validate(); !s) return s.error();
  Platformer2dSession session;
  session.desc_ = desc;
  if (auto s = session.build_world(); !s) return s.error();
  return session;
}

Status Platformer2dSession::build_world() {
  Physics2DConfig cfg;
  cfg.gravity_y = desc_.config.gravity_y;
  world_ = Physics2DWorld(cfg);
  for (const auto& solid : desc_.solids) {
    Body2DDesc body;
    body.is_static = true;
    body.shape = Shape2DKind::Box;
    body.x = solid.x;
    body.y = solid.y;
    body.half_x = solid.half_x;
    body.half_y = solid.half_y;
    body.friction = solid.friction;
    if (auto idx = world_.add_body(body); !idx) return idx.error();
  }
  Body2DDesc player;
  player.shape = Shape2DKind::Circle;
  player.radius = desc_.player_radius;
  player.x = desc_.spawn_x;
  player.y = desc_.spawn_y;
  player.friction = 0.6;
  auto idx = world_.add_body(player);
  if (!idx) return idx.error();
  player_ = idx.value();
  return ok_status();
}

Status Platformer2dSession::frame(double move, bool jump) {
  if (!finite(move) || move < -1.0 || move > 1.0)
    return bad("platformer2d move out of [-1,1]");
  if (phase_ != Platformer2dPhase::Playing) return ok_status();
  const Body2DState st = player_state();
  const bool grounded = std::abs(st.vy) < 0.6 && st.y < 2.6;
  if (jump && grounded)
    if (auto s = world_.apply_impulse(player_, 0.0,
                                      desc_.config.jump_impulse);
        !s)
      return s;
  if (move != 0.0)
    if (auto s = world_.apply_impulse(
            player_, move * desc_.config.move_impulse, 0.0);
        !s)
      return s;
  if (auto s = world_.step(1.0 / 60.0); !s) return s;
  ++steps_;
  const Body2DState now = player_state();
  if (now.x >= desc_.config.goal_x && now.y < desc_.config.goal_max_y)
    phase_ = Platformer2dPhase::Won;
  else if (now.y < desc_.config.kill_y)
    phase_ = Platformer2dPhase::Lost;
  return ok_status();
}

Status Platformer2dSession::restart() {
  if (auto s = build_world(); !s) return s;
  phase_ = Platformer2dPhase::Playing;
  steps_ = 0;
  return ok_status();
}

Status Platformer2dSession::apply_config_edit(
    const Platformer2dConfig& config) {
  if (auto s = config.validate(); !s) return s;
  const Body2DState saved = player_state();
  const bool gravity_changed = config.gravity_y != desc_.config.gravity_y;
  desc_.config = config;
  if (gravity_changed) {
    if (auto s = build_world(); !s) return s;
    if (auto s = world_.set_body_state(player_, saved); !s) return s;
  }
  return ok_status();
}

Body2DState Platformer2dSession::player_state() const {
  auto st = world_.body_state(player_);
  return st ? st.value() : Body2DState{};
}

std::string Platformer2dSession::serialize_save() const {
  const Body2DState st = player_state();
  std::ostringstream body;
  body << "wf-platformer2d-save 1\n";
  body << "config " << num(desc_.config.gravity_y) << ' '
       << num(desc_.config.move_impulse) << ' '
       << num(desc_.config.jump_impulse) << ' '
       << num(desc_.config.goal_x) << ' '
       << num(desc_.config.goal_max_y) << ' '
       << num(desc_.config.kill_y) << "\n";
  body << "phase " << static_cast<std::uint32_t>(phase_) << "\n";
  body << "steps " << steps_ << "\n";
  body << "player " << num(st.x) << ' ' << num(st.y) << ' '
       << num(st.angle) << ' ' << num(st.vx) << ' ' << num(st.vy)
       << ' ' << num(st.angular_velocity) << ' '
       << (st.sleeping ? 1 : 0) << "\n";
  const std::string payload = body.str();
  char tail[48];
  std::snprintf(tail, sizeof(tail), "checksum %016llx\n",
                static_cast<unsigned long long>(fnv1a(payload)));
  return payload + tail;
}

Status Platformer2dSession::load_save(const std::string& text) {
  const std::string marker = "checksum ";
  const std::size_t at = text.rfind(marker);
  if (at == std::string::npos)
    return make_error(ErrorCode::ParseError,
                      "platformer2d save: checksum missing");
  const std::string payload = text.substr(0, at);
  std::uint64_t want = 0;
  int consumed = 0;
  const char* tail = text.c_str() + at + marker.size();
  bool trailing = false;
  if (std::sscanf(tail, "%llx%n",
                  reinterpret_cast<unsigned long long*>(&want),
                  &consumed) == 1)
    for (const char* q = tail + consumed; *q; ++q)
      if (*q != ' ' && *q != '\n' && *q != '\r' && *q != '\t')
        trailing = true;
  if (consumed == 0 || trailing || want != fnv1a(payload))
    return make_error(ErrorCode::ChecksumMismatch,
                      "platformer2d save: checksum mismatch");
  std::istringstream in(payload);
  std::string tag;
  int version = 0;
  if (!(in >> tag >> version) || tag != "wf-platformer2d-save")
    return make_error(ErrorCode::ParseError,
                      "platformer2d save: bad header");
  if (version != 1)
    return make_error(ErrorCode::ParseError,
                      "platformer2d save: unsupported version");
  Platformer2dConfig cfg;
  std::uint32_t phase = 0;
  std::uint64_t steps = 0;
  Body2DState st;
  int sleeping = 0;
  std::string key;
  if (!(in >> key) || key != "config" || !(in >> cfg.gravity_y) ||
      !(in >> cfg.move_impulse) || !(in >> cfg.jump_impulse) ||
      !(in >> cfg.goal_x) || !(in >> cfg.goal_max_y) ||
      !(in >> cfg.kill_y))
    return make_error(ErrorCode::ParseError,
                      "platformer2d save: bad config");
  if (auto s = cfg.validate(); !s) return s;
  if (!(in >> key) || key != "phase" || !(in >> phase) || phase > 2)
    return make_error(ErrorCode::ParseError,
                      "platformer2d save: bad phase");
  if (!(in >> key) || key != "steps" || !(in >> steps))
    return make_error(ErrorCode::ParseError,
                      "platformer2d save: bad steps");
  if (!(in >> key) || key != "player" || !(in >> st.x) ||
      !(in >> st.y) || !(in >> st.angle) || !(in >> st.vx) ||
      !(in >> st.vy) || !(in >> st.angular_velocity) ||
      !(in >> sleeping))
    return make_error(ErrorCode::ParseError,
                      "platformer2d save: bad player");
  st.sleeping = sleeping != 0;
  // Fully parsed: commit into a scratch session first so a
  // late failure cannot half-replace the live session.
  Platformer2dSession next = *this;
  next.desc_.config = cfg;
  if (auto s = next.build_world(); !s) return s;
  if (auto s = next.world_.set_body_state(next.player_, st); !s)
    return s;
  next.phase_ = static_cast<Platformer2dPhase>(phase);
  next.steps_ = steps;
  *this = next;
  return ok_status();
}

std::string Platformer2dSession::evidence_summary() const {
  const Body2DState st = player_state();
  std::ostringstream out;
  out << "platformer_2d carrier phase=" << to_string(phase_)
      << " steps=" << steps_ << " player_x=" << num(st.x)
      << " player_y=" << num(st.y) << " state_hash=";
  char hash[24];
  std::snprintf(hash, sizeof(hash), "%016llx",
                static_cast<unsigned long long>(state_hash()));
  out << hash;
  return out.str();
}


namespace {
// Bounded counts: a corrupt/hostile buffer must not force
// unbounded allocation before validation completes.
constexpr std::uint32_t kMaxStateItems = 4096;
Status read_f64_field(BinaryReader& r, double* out, const char* name) {
  auto got = r.read_f64();
  if (!got) return got.error();
  if (!finite(got.value()))
    return bad((std::string("platformer2d state invalid: ") + name)
                   .c_str());
  *out = got.value();
  return ok_status();
}
}  // namespace

std::vector<std::uint8_t> Platformer2dSession::serialize_state()
    const {
  BinaryWriter w;
  w.write_header(kStateMagic, kStateVersion);
  const Platformer2dConfig& c = desc_.config;
  for (double v : {c.gravity_y, c.move_impulse, c.jump_impulse,
                   c.goal_x, c.goal_max_y, c.kill_y})
    w.write_f64(v);
  w.write_u32(static_cast<std::uint32_t>(desc_.solids.size()));
  for (const auto& s : desc_.solids)
    for (double v : {s.x, s.y, s.half_x, s.half_y, s.friction})
      w.write_f64(v);
  for (double v : {desc_.spawn_x, desc_.spawn_y, desc_.player_radius})
    w.write_f64(v);
  const Body2DState st = player_state();
  for (double v :
       {st.x, st.y, st.angle, st.vx, st.vy, st.angular_velocity})
    w.write_f64(v);
  w.write_bool(st.sleeping);
  w.write_u32(static_cast<std::uint32_t>(phase_));
  w.write_u64(steps_);
  w.finalize_with_crc();
  return w.bytes();
}

Status Platformer2dSession::restore_state(
    const std::vector<std::uint8_t>& bytes) {
  BinaryReader r(bytes);
  if (auto s = r.verify_crc(); !s) return s;
  auto header = r.read_header(kStateMagic, kStateVersion, kStateVersion);
  if (!header) return header.error();
  // Parse into a candidate; commit only on full success so
  // any rejection retains the live session untouched.
  Platformer2dLevelDesc desc;
  double* cfg_fields[] = {&desc.config.gravity_y,
                          &desc.config.move_impulse,
                          &desc.config.jump_impulse,
                          &desc.config.goal_x,
                          &desc.config.goal_max_y,
                          &desc.config.kill_y};
  const char* cfg_names[] = {"gravity_y", "move_impulse",
                             "jump_impulse", "goal_x",
                             "goal_max_y", "kill_y"};
  for (std::size_t i = 0; i < 6; ++i)
    if (auto s = read_f64_field(r, cfg_fields[i], cfg_names[i]); !s)
      return s;
  auto solid_count = r.read_u32();
  if (!solid_count) return solid_count.error();
  if (solid_count.value() == 0 ||
      solid_count.value() > kMaxStateItems)
    return bad("platformer2d state solid count invalid");
  desc.solids.resize(solid_count.value());
  for (auto& solid : desc.solids) {
    double* fields[] = {&solid.x, &solid.y, &solid.half_x,
                        &solid.half_y, &solid.friction};
    const char* names[] = {"solid.x", "solid.y", "solid.half_x",
                           "solid.half_y", "solid.friction"};
    for (std::size_t i = 0; i < 5; ++i)
      if (auto s = read_f64_field(r, fields[i], names[i]); !s)
        return s;
  }
  double* desc_fields[] = {&desc.spawn_x, &desc.spawn_y,
                           &desc.player_radius};
  const char* desc_names[] = {"spawn_x", "spawn_y", "player_radius"};
  for (std::size_t i = 0; i < 3; ++i)
    if (auto s = read_f64_field(r, desc_fields[i], desc_names[i]); !s)
      return s;
  if (auto s = desc.validate(); !s) return s;
  Body2DState st;
  double* player_fields[] = {&st.x, &st.y, &st.angle,
                             &st.vx, &st.vy, &st.angular_velocity};
  const char* player_names[] = {"player.x", "player.y", "player.angle",
                                "player.vx", "player.vy",
                                "player.angular_velocity"};
  for (std::size_t i = 0; i < 6; ++i)
    if (auto s = read_f64_field(r, player_fields[i], player_names[i]);
        !s)
      return s;
  auto sleeping = r.read_bool();
  if (!sleeping) return sleeping.error();
  st.sleeping = sleeping.value();
  auto phase = r.read_u32();
  if (!phase) return phase.error();
  if (phase.value() > 2) return bad("platformer2d state phase unknown");
  auto steps = r.read_u64();
  if (!steps) return steps.error();
  if (!r.at_end()) return bad("platformer2d state trailing bytes");
  auto created = Platformer2dSession::create(desc);
  if (!created) return created.error();
  Platformer2dSession candidate = created.value();
  if (auto s = candidate.world_.set_body_state(candidate.player_, st);
      !s)
    return s;
  candidate.phase_ = static_cast<Platformer2dPhase>(phase.value());
  candidate.steps_ = steps.value();
  *this = candidate;
  return ok_status();
}

Status Platformer2dSession::save_state(const std::string& path) const {
  if (path.empty()) return bad("platformer2d state path empty");
  return fs::write_binary_file_atomic(path, serialize_state());
}

Status Platformer2dSession::load_state(const std::string& path) {
  auto bytes = fs::read_binary_file(path);
  if (!bytes) return bytes.error();
  return restore_state(bytes.value());
}

}  // namespace wf::framework
