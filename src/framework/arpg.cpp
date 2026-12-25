// arpg runtime carrier (B11-01). See header.
#include "weftforge/framework/arpg.h"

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
constexpr double kDt = 1.0 / 60.0;
}  // namespace

Status ArpgConfig::validate() const {
  if (!finite(move_speed) || move_speed <= 0.0)
    return bad("arpg move_speed must be > 0");
  if (player_damage <= 0) return bad("arpg player_damage must be > 0");
  if (!finite(attack_range) || attack_range <= 0.0)
    return bad("arpg attack_range must be > 0");
  if (!finite(attack_cooldown_s) || attack_cooldown_s <= 0.0)
    return bad("arpg attack_cooldown_s must be > 0");
  if (!finite(enemy_speed) || enemy_speed <= 0.0)
    return bad("arpg enemy_speed must be > 0");
  if (enemy_damage <= 0) return bad("arpg enemy_damage must be > 0");
  if (!finite(enemy_attack_range) || enemy_attack_range <= 0.0)
    return bad("arpg enemy_attack_range must be > 0");
  if (!finite(enemy_cooldown_s) || enemy_cooldown_s <= 0.0)
    return bad("arpg enemy_cooldown_s must be > 0");
  if (xp_per_kill < 0 || gold_per_kill < 0)
    return bad("arpg kill rewards must be >= 0");
  return ok_status();
}

Status ArpgEnemyDesc::validate() const {
  if (!finite(x) || !finite(y)) return bad("arpg enemy position invalid");
  if (hp <= 0) return bad("arpg enemy hp must be > 0");
  return ok_status();
}

Status ArpgLevelDesc::validate() const {
  if (auto s = config.validate(); !s) return s;
  if (enemies.empty()) return bad("arpg level has no enemies");
  for (const auto& e : enemies)
    if (auto s = e.validate(); !s) return s;
  if (!finite(spawn_x) || !finite(spawn_y) || !finite(arena_half) ||
      arena_half <= 0.0)
    return bad("arpg spawn/arena invalid");
  return ok_status();
}

ArpgLevelDesc arpg_default_level() {
  ArpgLevelDesc desc;
  desc.enemies = {{4.0, 0.0, 50}, {8.0, 1.5, 50}, {12.0, -1.5, 75}};
  return desc;
}

const char* to_string(ArpgPhase phase) {
  switch (phase) {
    case ArpgPhase::Playing: return "playing";
    case ArpgPhase::Won: return "won";
    case ArpgPhase::Lost: return "lost";
  }
  return "unknown";
}

Status ArpgSession::reset_world() {
  world_ = RpgWorld();
  if (auto s = world_.create_player(); !s) return s;
  QuestDef quest;
  quest.id = "arpg_clear";
  quest.title = "Clear the arena";
  quest.giver_npc = "elder";
  quest.objective_target =
      static_cast<std::int64_t>(desc_.enemies.size());
  quest.reward_xp = 50;
  quest.reward_gold = 20;
  quest.reward_item = "potion";
  quest.reward_item_count = 1;
  if (auto s = world_.define_quest(quest); !s) return s;
  if (auto s = world_.accept_quest("arpg_clear"); !s) return s;
  enemies_.clear();
  enemy_cooldowns_.clear();
  for (const auto& e : desc_.enemies) {
    enemies_.push_back({e.x, e.y, e.hp, true});
    enemy_cooldowns_.push_back(0.0);
  }
  px_ = desc_.spawn_x;
  py_ = desc_.spawn_y;
  attack_cooldown_ = 0.0;
  phase_ = ArpgPhase::Playing;
  steps_ = 0;
  kills_ = 0;
  return ok_status();
}

Result<ArpgSession> ArpgSession::create(const ArpgLevelDesc& desc) {
  if (auto s = desc.validate(); !s) return s.error();
  ArpgSession session;
  session.desc_ = desc;
  if (auto s = session.reset_world(); !s) return s.error();
  return session;
}

Status ArpgSession::restart() { return reset_world(); }

Status ArpgSession::frame(double move_x, double move_y, bool attack) {
  if (!finite(move_x) || !finite(move_y) ||
      move_x * move_x + move_y * move_y > 1.0001)
    return bad("arpg move vector invalid");
  if (phase_ != ArpgPhase::Playing) return ok_status();
  const ArpgConfig& cfg = desc_.config;
  px_ += move_x * cfg.move_speed * kDt;
  py_ += move_y * cfg.move_speed * kDt;
  const double a = desc_.arena_half;
  px_ = std::max(-a, std::min(a, px_));
  py_ = std::max(-a, std::min(a, py_));
  attack_cooldown_ = std::max(0.0, attack_cooldown_ - kDt);

  if (attack && attack_cooldown_ <= 0.0) {
    std::size_t best = enemies_.size();
    double best_d = cfg.attack_range;
    for (std::size_t i = 0; i < enemies_.size(); ++i) {
      if (!enemies_[i].alive) continue;
      const double dx = enemies_[i].x - px_;
      const double dy = enemies_[i].y - py_;
      const double d = std::sqrt(dx * dx + dy * dy);
      if (d <= best_d) {
        best_d = d;
        best = i;
      }
    }
    if (best < enemies_.size()) {
      attack_cooldown_ = cfg.attack_cooldown_s;
      ArpgEnemyState& e = enemies_[best];
      e.hp -= cfg.player_damage;
      if (e.hp <= 0 && e.alive) {
        e.alive = false;
        ++kills_;
        (void)world_.gain_xp(cfg.xp_per_kill);
        (void)world_.add_gold(cfg.gold_per_kill);
        (void)world_.advance_quest("arpg_clear", 1);
      }
    }
  }

  for (std::size_t i = 0; i < enemies_.size(); ++i) {
    ArpgEnemyState& e = enemies_[i];
    if (!e.alive) continue;
    enemy_cooldowns_[i] = std::max(0.0, enemy_cooldowns_[i] - kDt);
    const double dx = px_ - e.x;
    const double dy = py_ - e.y;
    const double d = std::sqrt(dx * dx + dy * dy);
    if (d > cfg.enemy_attack_range && d > 1e-9) {
      const double step = std::min(cfg.enemy_speed * kDt, d);
      e.x += dx / d * step;
      e.y += dy / d * step;
    } else if (enemy_cooldowns_[i] <= 0.0) {
      enemy_cooldowns_[i] = cfg.enemy_cooldown_s;
      (void)world_.damage(cfg.enemy_damage);
    }
  }

  ++steps_;
  auto player = world_.player_state();
  if (player.ok() && !player.value().alive) {
    phase_ = ArpgPhase::Lost;
  } else if (kills_ ==
             static_cast<std::int64_t>(desc_.enemies.size())) {
    (void)world_.turn_in_quest("arpg_clear");
    phase_ = ArpgPhase::Won;
  }
  return ok_status();
}

Status ArpgSession::apply_config_edit(const ArpgConfig& config) {
  if (auto s = config.validate(); !s) return s;
  desc_.config = config;
  return ok_status();
}

std::uint64_t ArpgSession::state_hash() const {
  std::ostringstream body;
  body << num(px_) << ' ' << num(py_) << ' ' << steps_ << ' ' << kills_
       << ' ' << static_cast<std::uint32_t>(phase_) << '\n';
  for (const auto& e : enemies_)
    body << num(e.x) << ' ' << num(e.y) << ' ' << e.hp << ' '
         << (e.alive ? 1 : 0) << '\n';
  body << world_.serialize();
  return fnv1a(body.str());
}

std::string ArpgSession::serialize_save() const {
  std::ostringstream body;
  body << "wf-arpg-save v1\n";
  const ArpgConfig& c = desc_.config;
  body << "config " << num(c.move_speed) << ' ' << c.player_damage << ' '
       << num(c.attack_range) << ' ' << num(c.attack_cooldown_s) << ' '
       << num(c.enemy_speed) << ' ' << c.enemy_damage << ' '
       << num(c.enemy_attack_range) << ' ' << num(c.enemy_cooldown_s)
       << ' ' << c.xp_per_kill << ' ' << c.gold_per_kill << "\n";
  body << "session " << num(px_) << ' ' << num(py_) << ' ' << steps_
       << ' ' << kills_ << ' ' << static_cast<std::uint32_t>(phase_)
       << ' ' << num(attack_cooldown_) << "\n";
  for (std::size_t i = 0; i < enemies_.size(); ++i) {
    const auto& e = enemies_[i];
    body << "enemy " << num(e.x) << ' ' << num(e.y) << ' ' << e.hp
         << ' ' << (e.alive ? 1 : 0) << ' ' << num(enemy_cooldowns_[i])
         << "\n";
  }
  std::istringstream rpg(world_.serialize());
  std::string line;
  while (std::getline(rpg, line)) body << "rpg|" << line << "\n";
  const std::string text = body.str();
  std::ostringstream out;
  out << text << "checksum " << fnv1a(text) << "\n";
  return out.str();
}

Status ArpgSession::load_save(const std::string& text) {
  const std::string marker = "\nchecksum ";
  const std::size_t pos = text.rfind(marker);
  if (pos == std::string::npos)
    return make_error(ErrorCode::ParseError, "arpg save checksum missing");
  const std::string body = text.substr(0, pos + 1);
  std::uint64_t stored = 0;
  {
    std::istringstream tail(text.substr(pos + marker.size()));
    std::string extra;
    if (!(tail >> stored) || (tail >> extra))
      return make_error(ErrorCode::ParseError,
                        "arpg save checksum malformed");
  }
  if (stored != fnv1a(body))
    return make_error(ErrorCode::ChecksumMismatch,
                      "arpg save checksum mismatch");

  // Parse into a candidate; commit only on full success.
  auto created = ArpgSession::create(desc_);
  if (!created.ok()) return created.error();
  ArpgSession candidate = created.value();
  std::istringstream in(body);
  std::string line;
  if (!std::getline(in, line) || line != "wf-arpg-save v1")
    return make_error(ErrorCode::ParseError,
                      "arpg save header/version mismatch");
  std::string rpg_text;
  std::size_t enemy_lines = 0;
  bool saw_session = false;
  while (std::getline(in, line)) {
    if (line.rfind("rpg|", 0) == 0) {
      rpg_text += line.substr(4) + "\n";
      continue;
    }
    std::istringstream ls(line);
    std::string kind;
    ls >> kind;
    if (kind == "config") {
      ArpgConfig c;
      if (!(ls >> c.move_speed >> c.player_damage >> c.attack_range >>
            c.attack_cooldown_s >> c.enemy_speed >> c.enemy_damage >>
            c.enemy_attack_range >> c.enemy_cooldown_s >> c.xp_per_kill >>
            c.gold_per_kill))
        return make_error(ErrorCode::ParseError, "arpg save config malformed");
      if (auto s = c.validate(); !s) return s;
      candidate.desc_.config = c;
    } else if (kind == "session") {
      std::uint32_t phase = 0;
      if (!(ls >> candidate.px_ >> candidate.py_ >> candidate.steps_ >>
            candidate.kills_ >> phase >> candidate.attack_cooldown_) ||
          phase > 2 || !finite(candidate.px_) || !finite(candidate.py_))
        return make_error(ErrorCode::ParseError,
                          "arpg save session malformed");
      candidate.phase_ = static_cast<ArpgPhase>(phase);
      saw_session = true;
    } else if (kind == "enemy") {
      if (enemy_lines >= candidate.enemies_.size())
        return make_error(ErrorCode::ParseError,
                          "arpg save enemy count mismatch");
      ArpgEnemyState e;
      int alive = 0;
      double cooldown = 0.0;
      if (!(ls >> e.x >> e.y >> e.hp >> alive >> cooldown) ||
          !finite(e.x) || !finite(e.y))
        return make_error(ErrorCode::ParseError, "arpg save enemy malformed");
      e.alive = alive != 0;
      candidate.enemies_[enemy_lines] = e;
      candidate.enemy_cooldowns_[enemy_lines] = cooldown;
      ++enemy_lines;
    } else {
      return make_error(ErrorCode::ParseError,
                        "arpg save unknown line: " + line);
    }
  }
  if (!saw_session || enemy_lines != candidate.enemies_.size() ||
      rpg_text.empty())
    return make_error(ErrorCode::ParseError, "arpg save incomplete");
  if (auto s = candidate.world_.deserialize(rpg_text); !s) return s;
  *this = candidate;
  return ok_status();
}

std::string ArpgSession::evidence_summary() const {
  auto player = world_.player_state();
  std::ostringstream out;
  out << "arpg carrier phase=" << to_string(phase_)
      << " steps=" << steps_ << " kills=" << kills_;
  if (player.ok())
    out << " level=" << player.value().level
        << " hp=" << player.value().hp
        << " gold=" << player.value().gold;
  out << " state_hash=" << state_hash();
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
    return bad((std::string("arpg state invalid: ") + name).c_str());
  *out = got.value();
  return ok_status();
}
}  // namespace

std::vector<std::uint8_t> ArpgSession::serialize_state() const {
  BinaryWriter w;
  w.write_header(kStateMagic, kStateVersion);
  const ArpgConfig& c = desc_.config;
  w.write_f64(c.move_speed);
  w.write_i64(c.player_damage);
  w.write_f64(c.attack_range);
  w.write_f64(c.attack_cooldown_s);
  w.write_f64(c.enemy_speed);
  w.write_i64(c.enemy_damage);
  w.write_f64(c.enemy_attack_range);
  w.write_f64(c.enemy_cooldown_s);
  w.write_i64(c.xp_per_kill);
  w.write_i64(c.gold_per_kill);
  w.write_u32(static_cast<std::uint32_t>(desc_.enemies.size()));
  for (const auto& e : desc_.enemies) {
    w.write_f64(e.x);
    w.write_f64(e.y);
    w.write_i64(e.hp);
  }
  for (double v : {desc_.spawn_x, desc_.spawn_y, desc_.arena_half})
    w.write_f64(v);
  w.write_f64(px_);
  w.write_f64(py_);
  w.write_u64(steps_);
  w.write_i64(kills_);
  w.write_u32(static_cast<std::uint32_t>(phase_));
  w.write_f64(attack_cooldown_);
  for (std::size_t i = 0; i < enemies_.size(); ++i) {
    const auto& e = enemies_[i];
    w.write_f64(e.x);
    w.write_f64(e.y);
    w.write_i64(e.hp);
    w.write_bool(e.alive);
    w.write_f64(enemy_cooldowns_[i]);
  }
  w.write_string(world_.serialize());
  w.finalize_with_crc();
  return w.bytes();
}

Status ArpgSession::restore_state(
    const std::vector<std::uint8_t>& bytes) {
  BinaryReader r(bytes);
  if (auto s = r.verify_crc(); !s) return s;
  auto header = r.read_header(kStateMagic, kStateVersion, kStateVersion);
  if (!header) return header.error();
  // Parse into a candidate; commit only on full success so
  // any rejection retains the live session untouched.
  ArpgLevelDesc desc;
  ArpgConfig& c = desc.config;
  if (auto s = read_f64_field(r, &c.move_speed, "move_speed"); !s)
    return s;
  auto read_i64 = [&](std::int64_t* out) -> Status {
    auto got = r.read_i64();
    if (!got) return got.error();
    *out = got.value();
    return ok_status();
  };
  if (auto s = read_i64(&c.player_damage); !s) return s;
  if (auto s = read_f64_field(r, &c.attack_range, "attack_range"); !s)
    return s;
  if (auto s = read_f64_field(r, &c.attack_cooldown_s,
                              "attack_cooldown_s");
      !s)
    return s;
  if (auto s = read_f64_field(r, &c.enemy_speed, "enemy_speed"); !s)
    return s;
  if (auto s = read_i64(&c.enemy_damage); !s) return s;
  if (auto s = read_f64_field(r, &c.enemy_attack_range,
                              "enemy_attack_range");
      !s)
    return s;
  if (auto s = read_f64_field(r, &c.enemy_cooldown_s,
                              "enemy_cooldown_s");
      !s)
    return s;
  if (auto s = read_i64(&c.xp_per_kill); !s) return s;
  if (auto s = read_i64(&c.gold_per_kill); !s) return s;
  auto enemy_count = r.read_u32();
  if (!enemy_count) return enemy_count.error();
  if (enemy_count.value() == 0 ||
      enemy_count.value() > kMaxStateItems)
    return bad("arpg state enemy count invalid");
  desc.enemies.resize(enemy_count.value());
  for (auto& e : desc.enemies) {
    if (auto s = read_f64_field(r, &e.x, "enemy_desc.x"); !s) return s;
    if (auto s = read_f64_field(r, &e.y, "enemy_desc.y"); !s) return s;
    if (auto s = read_i64(&e.hp); !s) return s;
  }
  double* desc_fields[] = {&desc.spawn_x, &desc.spawn_y,
                           &desc.arena_half};
  const char* desc_names[] = {"spawn_x", "spawn_y", "arena_half"};
  for (std::size_t i = 0; i < 3; ++i)
    if (auto s = read_f64_field(r, desc_fields[i], desc_names[i]); !s)
      return s;
  if (auto s = desc.validate(); !s) return s;
  double px = 0.0, py = 0.0, attack_cooldown = 0.0;
  if (auto s = read_f64_field(r, &px, "px"); !s) return s;
  if (auto s = read_f64_field(r, &py, "py"); !s) return s;
  auto steps = r.read_u64();
  if (!steps) return steps.error();
  std::int64_t kills = 0;
  if (auto s = read_i64(&kills); !s) return s;
  if (kills < 0 ||
      kills > static_cast<std::int64_t>(desc.enemies.size()))
    return bad("arpg state kills out of range");
  auto phase = r.read_u32();
  if (!phase) return phase.error();
  if (phase.value() > 2) return bad("arpg state phase unknown");
  if (auto s = read_f64_field(r, &attack_cooldown, "attack_cooldown");
      !s)
    return s;
  if (attack_cooldown < 0.0)
    return bad("arpg state attack cooldown negative");
  std::vector<ArpgEnemyState> enemies(desc.enemies.size());
  std::vector<double> cooldowns(desc.enemies.size(), 0.0);
  std::int64_t dead = 0;
  for (std::size_t i = 0; i < enemies.size(); ++i) {
    auto& e = enemies[i];
    if (auto s = read_f64_field(r, &e.x, "enemy.x"); !s) return s;
    if (auto s = read_f64_field(r, &e.y, "enemy.y"); !s) return s;
    if (auto s = read_i64(&e.hp); !s) return s;
    auto alive = r.read_bool();
    if (!alive) return alive.error();
    e.alive = alive.value();
    // frame() invariant: alive exactly when hp > 0, and
    // kills counts the dead.
    if (e.alive != (e.hp > 0))
      return bad("arpg state enemy alive/hp inconsistent");
    if (!e.alive) ++dead;
    if (auto s = read_f64_field(r, &cooldowns[i], "enemy_cooldown");
        !s)
      return s;
    if (cooldowns[i] < 0.0)
      return bad("arpg state enemy cooldown negative");
  }
  if (dead != kills) return bad("arpg state kills/dead mismatch");
  auto rpg_text = r.read_string();
  if (!rpg_text) return rpg_text.error();
  if (!r.at_end()) return bad("arpg state trailing bytes");
  auto created = ArpgSession::create(desc);
  if (!created) return created.error();
  ArpgSession candidate = created.value();
  if (auto s = candidate.world_.deserialize(rpg_text.value()); !s)
    return s;
  candidate.enemies_ = std::move(enemies);
  candidate.enemy_cooldowns_ = std::move(cooldowns);
  candidate.px_ = px;
  candidate.py_ = py;
  candidate.attack_cooldown_ = attack_cooldown;
  candidate.phase_ = static_cast<ArpgPhase>(phase.value());
  candidate.steps_ = steps.value();
  candidate.kills_ = kills;
  *this = candidate;
  return ok_status();
}

Status ArpgSession::save_state(const std::string& path) const {
  if (path.empty()) return bad("arpg state path empty");
  return fs::write_binary_file_atomic(path, serialize_state());
}

Status ArpgSession::load_state(const std::string& path) {
  auto bytes = fs::read_binary_file(path);
  if (!bytes) return bytes.error();
  return restore_state(bytes.value());
}

}  // namespace wf::framework
