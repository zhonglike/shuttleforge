#include "weftforge/framework/rpg.h"

#include <algorithm>
#include <sstream>

namespace wf::framework {
namespace {

Error err(ErrorCode code, const std::string& msg) {
  return make_error(code, msg);
}
bool valid_id(const std::string& id) {
  if (id.empty()) return false;
  for (char c : id)
    if (!(c >= 'a' && c <= 'z') && !(c >= 'A' && c <= 'Z') &&
        !(c >= '0' && c <= '9') && c != '_' && c != '-')
      return false;
  return true;
}

}  // namespace

std::uint64_t rpg_state_hash(const std::string& text) {
  std::uint64_t h = 1469598103934665603ull;
  for (unsigned char c : text) {
    h ^= c;
    h *= 1099511628211ull;
  }
  return h;
}

const char* to_string(QuestState state) {
  switch (state) {
    case QuestState::Available: return "available";
    case QuestState::Active: return "active";
    case QuestState::ReadyToTurnIn: return "ready_to_turn_in";
    case QuestState::Completed: return "completed";
    case QuestState::Failed: return "failed";
  }
  return "unknown";
}

Status QuestDef::validate() const {
  if (!valid_id(id))
    return err(ErrorCode::InvalidArgument, "quest id invalid: " + id);
  if (objective_target <= 0)
    return err(ErrorCode::InvalidArgument,
               "quest objective_target must be > 0: " + id);
  if (reward_xp < 0 || reward_gold < 0 || reward_item_count < 0)
    return err(ErrorCode::InvalidArgument, "quest reward negative: " + id);
  if (!reward_item.empty() && reward_item_count <= 0)
    return err(ErrorCode::InvalidArgument,
               "quest reward item count must be > 0: " + id);
  return ok_status();
}

RpgWorld::RpgWorld() {
  ComponentSchema character;
  character.name = "character";
  character.fields = {
      {"level", LogicFieldType::I64, std::int64_t{1}},
      {"xp", LogicFieldType::I64, std::int64_t{0}},
      {"hp", LogicFieldType::I64, std::int64_t{100}},
      {"max_hp", LogicFieldType::I64, std::int64_t{100}},
      {"gold", LogicFieldType::I64, std::int64_t{0}},
      {"alive", LogicFieldType::Bool, true},
  };
  (void)logic_.register_component(character);
}

Status RpgWorld::create_player() {
  if (player_.valid())
    return err(ErrorCode::AlreadyExists, "player already created");
  player_ = logic_.create_entity();
  return logic_.add_component(player_, "character");
}

Result<std::int64_t> RpgWorld::player_field(const char* field) const {
  if (!player_.valid())
    return err(ErrorCode::NotInitialized, "no player");
  auto v = logic_.get_field(player_, "character", field);
  if (!v.ok()) return v.error();
  return std::get<std::int64_t>(v.value());
}
Status RpgWorld::set_player_field(const char* field, std::int64_t value) {
  if (!player_.valid())
    return err(ErrorCode::NotInitialized, "no player");
  return logic_.set_field(player_, "character", field, value);
}

Result<PlayerState> RpgWorld::player_state() const {
  if (!player_.valid())
    return err(ErrorCode::NotInitialized, "no player");
  PlayerState s;
  s.level = player_field("level").value();
  s.xp = player_field("xp").value();
  s.hp = player_field("hp").value();
  s.max_hp = player_field("max_hp").value();
  s.gold = player_field("gold").value();
  auto alive = logic_.get_field(player_, "character", "alive");
  s.alive = alive.ok() && std::get<bool>(alive.value());
  return s;
}

Result<std::int64_t> RpgWorld::gain_xp(std::int64_t amount) {
  if (amount < 0)
    return err(ErrorCode::InvalidArgument, "gain_xp amount negative");
  auto st = player_state();
  if (!st.ok()) return st.error();
  std::int64_t level = st.value().level;
  std::int64_t xp = st.value().xp + amount;
  std::int64_t gained = 0;
  while (xp >= xp_to_next(level)) {
    xp -= xp_to_next(level);
    ++level;
    ++gained;
  }
  (void)set_player_field("level", level);
  (void)set_player_field("xp", xp);
  if (gained > 0) {
    std::int64_t max_hp = 100 + (level - 1) * 10;
    (void)set_player_field("max_hp", max_hp);
    events_.push_back({"level_up", std::to_string(level)});
  }
  return gained;
}

Status RpgWorld::damage(std::int64_t amount) {
  if (amount < 0)
    return err(ErrorCode::InvalidArgument, "damage amount negative");
  auto st = player_state();
  if (!st.ok()) return st.error();
  if (!st.value().alive)
    return err(ErrorCode::InvalidArgument, "damage on dead player");
  std::int64_t hp = std::max<std::int64_t>(0, st.value().hp - amount);
  (void)set_player_field("hp", hp);
  if (hp == 0) {
    (void)logic_.set_field(player_, "character", "alive", false);
    events_.push_back({"died", ""});
  }
  return ok_status();
}

Status RpgWorld::heal(std::int64_t amount) {
  if (amount < 0)
    return err(ErrorCode::InvalidArgument, "heal amount negative");
  auto st = player_state();
  if (!st.ok()) return st.error();
  if (!st.value().alive)
    return err(ErrorCode::InvalidArgument, "heal on dead player");
  (void)set_player_field(
      "hp", std::min(st.value().max_hp, st.value().hp + amount));
  return ok_status();
}

Status RpgWorld::add_gold(std::int64_t amount) {
  if (amount < 0)
    return err(ErrorCode::InvalidArgument, "add_gold amount negative");
  auto gold = player_field("gold");
  if (!gold.ok()) return gold.error();
  return set_player_field("gold", gold.value() + amount);
}
Status RpgWorld::spend_gold(std::int64_t amount) {
  if (amount < 0)
    return err(ErrorCode::InvalidArgument, "spend_gold amount negative");
  auto gold = player_field("gold");
  if (!gold.ok()) return gold.error();
  if (gold.value() < amount)
    return err(ErrorCode::OutOfRange, "insufficient gold");
  return set_player_field("gold", gold.value() - amount);
}

Status RpgWorld::add_item(const std::string& item, std::int64_t count) {
  if (!valid_id(item) || count <= 0)
    return err(ErrorCode::InvalidArgument, "add_item invalid: " + item);
  inventory_[item] += count;
  return ok_status();
}
Status RpgWorld::remove_item(const std::string& item, std::int64_t count) {
  if (count <= 0)
    return err(ErrorCode::InvalidArgument, "remove_item count invalid");
  if (item_count(item) < count)
    return err(ErrorCode::OutOfRange, "insufficient item: " + item);
  inventory_[item] -= count;
  if (inventory_[item] == 0) inventory_.erase(item);
  return ok_status();
}
std::int64_t RpgWorld::item_count(const std::string& item) const {
  auto it = inventory_.find(item);
  return it == inventory_.end() ? 0 : it->second;
}

Status RpgWorld::define_quest(QuestDef def) {
  if (Status s = def.validate(); !s.ok()) return s;
  if (quests_.count(def.id))
    return err(ErrorCode::AlreadyExists, "quest already defined: " + def.id);
  QuestRuntime rt;
  rt.def = def;
  quests_[def.id] = rt;
  return ok_status();
}
Result<QuestState> RpgWorld::quest_state(const std::string& id) const {
  auto it = quests_.find(id);
  if (it == quests_.end())
    return err(ErrorCode::NotFound, "quest unknown: " + id);
  return it->second.state;
}
Result<std::int64_t> RpgWorld::quest_progress(const std::string& id) const {
  auto it = quests_.find(id);
  if (it == quests_.end())
    return err(ErrorCode::NotFound, "quest unknown: " + id);
  return it->second.progress;
}

Status RpgWorld::accept_quest(const std::string& id) {
  auto it = quests_.find(id);
  if (it == quests_.end())
    return err(ErrorCode::NotFound, "quest unknown: " + id);
  if (it->second.state != QuestState::Available)
    return err(ErrorCode::InvalidArgument,
               "quest not available: " + id + " (" +
                   to_string(it->second.state) + ")");
  const std::string& pre = it->second.def.prerequisite;
  if (!pre.empty()) {
    auto pit = quests_.find(pre);
    if (pit == quests_.end() || pit->second.state != QuestState::Completed)
      return err(ErrorCode::InvalidArgument,
                 "quest prerequisite not completed: " + pre);
  }
  it->second.state = QuestState::Active;
  events_.push_back({"quest_accepted", id});
  return ok_status();
}

Status RpgWorld::advance_quest(const std::string& id, std::int64_t units) {
  auto it = quests_.find(id);
  if (it == quests_.end())
    return err(ErrorCode::NotFound, "quest unknown: " + id);
  if (units <= 0)
    return err(ErrorCode::InvalidArgument, "advance units must be > 0");
  if (it->second.state != QuestState::Active)
    return err(ErrorCode::InvalidArgument,
               "quest not active: " + id + " (" +
                   to_string(it->second.state) + ")");
  it->second.progress =
      std::min(it->second.def.objective_target, it->second.progress + units);
  if (it->second.progress >= it->second.def.objective_target) {
    it->second.state = QuestState::ReadyToTurnIn;
    events_.push_back({"quest_ready", id});
  }
  return ok_status();
}

Status RpgWorld::turn_in_quest(const std::string& id) {
  auto it = quests_.find(id);
  if (it == quests_.end())
    return err(ErrorCode::NotFound, "quest unknown: " + id);
  if (it->second.state != QuestState::ReadyToTurnIn)
    return err(ErrorCode::InvalidArgument,
               "quest not ready to turn in: " + id + " (" +
                   to_string(it->second.state) + ")");
  const QuestDef& def = it->second.def;
  if (def.reward_gold > 0)
    if (Status s = add_gold(def.reward_gold); !s.ok()) return s;
  if (!def.reward_item.empty())
    if (Status s = add_item(def.reward_item, def.reward_item_count); !s.ok())
      return s;
  if (def.reward_xp > 0) {
    auto g = gain_xp(def.reward_xp);
    if (!g.ok()) return g.error();
  }
  it->second.state = QuestState::Completed;
  events_.push_back({"quest_completed", id});
  return ok_status();
}

Status RpgWorld::fail_quest(const std::string& id) {
  auto it = quests_.find(id);
  if (it == quests_.end())
    return err(ErrorCode::NotFound, "quest unknown: " + id);
  if (it->second.state != QuestState::Active &&
      it->second.state != QuestState::ReadyToTurnIn)
    return err(ErrorCode::InvalidArgument,
               "quest cannot fail from state: " + id);
  it->second.state = QuestState::Failed;
  events_.push_back({"quest_failed", id});
  return ok_status();
}

Result<std::string> RpgWorld::interact(const std::string& npc_id) const {
  if (!valid_id(npc_id))
    return err(ErrorCode::InvalidArgument, "npc id invalid: " + npc_id);
  // Highest-priority dialogue: ready > offer > in_progress
  // > done; deterministic quest-id order within a class.
  std::string best;
  int best_rank = -1;
  for (const auto& [id, rt] : quests_) {
    if (rt.def.giver_npc != npc_id) continue;
    int rank = -1;
    std::string key;
    switch (rt.state) {
      case QuestState::ReadyToTurnIn: rank = 3; key = "ready:"; break;
      case QuestState::Available: {
        // Unmet prerequisite: not an offer yet.
        const std::string& pre = rt.def.prerequisite;
        auto pit = quests_.find(pre);
        if (!pre.empty() &&
            (pit == quests_.end() ||
             pit->second.state != QuestState::Completed))
          break;
        rank = 2;
        key = "offer:";
        break;
      }
      case QuestState::Active: rank = 1; key = "in_progress:"; break;
      case QuestState::Completed: rank = 0; key = "done:"; break;
      case QuestState::Failed: break;
    }
    if (rank > best_rank) {
      best_rank = rank;
      best = key + id;
    }
  }
  if (best_rank < 0) return std::string("none:") + npc_id;
  return best;
}

void RpgWorld::set_flag(const std::string& flag, bool value) {
  flags_[flag] = value;
}
bool RpgWorld::flag(const std::string& flag) const {
  auto it = flags_.find(flag);
  return it != flags_.end() && it->second;
}

std::vector<RpgEvent> RpgWorld::drain_events() {
  std::vector<RpgEvent> out = events_;
  events_.clear();
  return out;
}

std::string RpgWorld::serialize() const {
  std::ostringstream body;
  body << "wf-rpg-save v" << kRpgSaveVersion << "\n";
  if (player_.valid()) {
    PlayerState s = player_state().value();
    body << "player " << s.level << ' ' << s.xp << ' ' << s.hp << ' '
         << s.max_hp << ' ' << s.gold << ' ' << (s.alive ? 1 : 0) << "\n";
  }
  for (const auto& [item, count] : inventory_)
    body << "item " << item << ' ' << count << "\n";
  for (const auto& [id, rt] : quests_)
    body << "quest " << id << ' ' << static_cast<std::uint32_t>(rt.state)
         << ' ' << rt.progress << "\n";
  for (const auto& [flag, value] : flags_)
    if (value) body << "flag " << flag << "\n";
  std::string text = body.str();
  std::ostringstream out;
  out << text << "checksum " << rpg_state_hash(text) << "\n";
  return out.str();
}

Status RpgWorld::deserialize(const std::string& text) {
  const std::string marker = "\nchecksum ";
  std::size_t pos = text.rfind(marker);
  if (pos == std::string::npos)
    return err(ErrorCode::ParseError, "rpg save checksum missing");
  std::string body = text.substr(0, pos + 1);
  std::uint64_t stored = 0;
  {
    std::istringstream tail(text.substr(pos + marker.size()));
    std::string extra;
    if (!(tail >> stored) || (tail >> extra))
      return err(ErrorCode::ParseError, "rpg save checksum malformed");
  }
  if (stored != rpg_state_hash(body))
    return err(ErrorCode::ChecksumMismatch, "rpg save checksum mismatch");

  // Parse into a candidate; commit only on full success.
  RpgWorld candidate;
  candidate.quests_ = quests_;  // definitions retained, states overwritten
  std::istringstream in(body);
  std::string line;
  if (!std::getline(in, line) ||
      line != "wf-rpg-save v" + std::to_string(kRpgSaveVersion))
    return err(ErrorCode::ParseError, "rpg save header/version mismatch");
  bool saw_player = false;
  while (std::getline(in, line)) {
    if (line.empty()) continue;
    std::istringstream ls(line);
    std::string kind;
    ls >> kind;
    if (kind == "player") {
      std::int64_t level, xp, hp, max_hp, gold;
      int alive;
      if (!(ls >> level >> xp >> hp >> max_hp >> gold >> alive) ||
          level < 1 || xp < 0 || hp < 0 || max_hp <= 0 || gold < 0)
        return err(ErrorCode::ParseError, "rpg save player malformed");
      if (Status s = candidate.create_player(); !s.ok()) return s;
      (void)candidate.set_player_field("level", level);
      (void)candidate.set_player_field("xp", xp);
      (void)candidate.set_player_field("hp", hp);
      (void)candidate.set_player_field("max_hp", max_hp);
      (void)candidate.set_player_field("gold", gold);
      (void)candidate.logic_.set_field(candidate.player_, "character",
                                       "alive", alive != 0);
      saw_player = true;
    } else if (kind == "item") {
      std::string item;
      std::int64_t count;
      if (!(ls >> item >> count) || !valid_id(item) || count <= 0)
        return err(ErrorCode::ParseError, "rpg save item malformed");
      candidate.inventory_[item] = count;
    } else if (kind == "quest") {
      std::string id;
      std::uint32_t state;
      std::int64_t progress;
      if (!(ls >> id >> state >> progress) || state > 4 || progress < 0)
        return err(ErrorCode::ParseError, "rpg save quest malformed");
      auto it = candidate.quests_.find(id);
      if (it == candidate.quests_.end())
        return err(ErrorCode::ParseError,
                   "rpg save quest undefined on load side: " + id);
      it->second.state = static_cast<QuestState>(state);
      it->second.progress = progress;
    } else if (kind == "flag") {
      std::string flag;
      if (!(ls >> flag) || !valid_id(flag))
        return err(ErrorCode::ParseError, "rpg save flag malformed");
      candidate.flags_[flag] = true;
    } else {
      return err(ErrorCode::ParseError, "rpg save unknown line: " + line);
    }
  }
  if (player_.valid() && !saw_player)
    return err(ErrorCode::ParseError, "rpg save player missing");
  // Commit (definitions already shared via candidate copy).
  logic_ = std::move(candidate.logic_);
  player_ = candidate.player_;
  inventory_ = std::move(candidate.inventory_);
  quests_ = std::move(candidate.quests_);
  flags_ = std::move(candidate.flags_);
  events_.clear();
  return ok_status();
}

// --- Session host / replica ---

Result<std::uint64_t> RpgSessionHost::join(const std::string& client_name) {
  if (client_name.empty())
    return err(ErrorCode::InvalidArgument, "client name empty");
  for (const auto& [id, name] : clients_)
    if (name == client_name)
      return err(ErrorCode::AlreadyExists,
                 "client already joined: " + client_name);
  std::uint64_t id = next_client_id_++;
  clients_[id] = client_name;
  last_sequence_[id] = 0;
  return id;
}

Status RpgSessionHost::leave(std::uint64_t client_id) {
  if (!clients_.erase(client_id))
    return err(ErrorCode::NotFound, "client unknown");
  last_sequence_.erase(client_id);
  return ok_status();
}

Snapshot RpgSessionHost::snapshot() const {
  Snapshot snap;
  snap.version = version_;
  snap.state_text = world_.serialize();
  snap.state_hash = rpg_state_hash(snap.state_text);
  return snap;
}

IntentAck RpgSessionHost::submit_intent(const ClientIntent& intent) {
  IntentAck ack;
  auto reject = [&](const std::string& reason) {
    ack.accepted = false;
    ack.rejection = reason;
    ack.snapshot = snapshot();
    return ack;
  };
  if (!clients_.count(intent.client_id))
    return reject("unknown_client");
  if (intent.sequence <= last_sequence_[intent.client_id])
    return reject("stale_sequence");
  last_sequence_[intent.client_id] = intent.sequence;

  Status s = ok_status();
  switch (intent.kind) {
    case IntentKind::AcceptQuest:
      s = world_.accept_quest(intent.target);
      break;
    case IntentKind::AdvanceQuest:
      s = world_.advance_quest(intent.target, intent.units);
      break;
    case IntentKind::TurnInQuest:
      s = world_.turn_in_quest(intent.target);
      break;
    case IntentKind::Interact: {
      auto dialogue = world_.interact(intent.target);
      if (!dialogue.ok()) return reject(dialogue.error().message);
      ack.dialogue = dialogue.value();
      break;
    }
  }
  if (!s.ok()) return reject(s.error().message);
  ++version_;
  ack.accepted = true;
  ack.snapshot = snapshot();
  return ack;
}

Status RpgClientReplica::apply_snapshot(const Snapshot& snapshot) {
  if (has_snapshot_ && snapshot.version <= applied_version_)
    return err(ErrorCode::OutOfRange, "snapshot version stale/out-of-order");
  if (snapshot.state_hash != rpg_state_hash(snapshot.state_text))
    return err(ErrorCode::ChecksumMismatch, "snapshot hash mismatch");
  // Replica needs the same quest definitions registered by
  // the host content; definitions travel with game data,
  // state travels in snapshots. Deserialize against the
  // replica's current definitions (all-or-nothing).
  if (Status s = world_.deserialize(snapshot.state_text); !s.ok()) return s;
  applied_version_ = snapshot.version;
  has_snapshot_ = true;
  return ok_status();
}

}  // namespace wf::framework
