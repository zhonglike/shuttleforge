#pragma once

// WEFTFORGE framework: M7 RPG/MMORPG basic loop (P4;
// Q7 adjudicated WF-M7-BATCH1-REVIEW-001: single-player
// RPG loop first, session/replication/authority contract
// with loopback tests; real networking is a separate
// task and is NOT present or claimed here).
//
// Single-player loop: player character (level/xp/hp/gold)
// on the WF-M7-002 logic layer, inventory, quest state
// machine (Available -> Active -> ReadyToTurnIn ->
// Completed, prerequisites + rewards), NPC interaction
// resolved by quest state, world flags, and versioned
// all-or-nothing save/load with checksum.
//
// Authority contract (loopback only, no sockets): a host
// owns the authoritative RpgWorld; clients join, send
// sequenced intents for their own player only, the host
// validates authority + sequence + game rules and replies
// with an ack plus a versioned snapshot; client replicas
// apply snapshots in version order. Interface existence
// is not networking: transport arrives separately.

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/framework/logic.h"

namespace wf::framework {

enum class QuestState : std::uint32_t {
  Available = 0,
  Active = 1,
  ReadyToTurnIn = 2,
  Completed = 3,
  Failed = 4,
};
const char* to_string(QuestState state);

struct QuestDef {
  std::string id;
  std::string title;
  std::string giver_npc;
  std::string prerequisite;  // quest id, empty = none
  std::int64_t objective_target = 1;  // progress units needed
  std::int64_t reward_xp = 0;
  std::int64_t reward_gold = 0;
  std::string reward_item;  // empty = none
  std::int64_t reward_item_count = 0;
  Status validate() const;
};

struct PlayerState {
  std::int64_t level = 1;
  std::int64_t xp = 0;        // xp into current level
  std::int64_t hp = 100;
  std::int64_t max_hp = 100;
  std::int64_t gold = 0;
  bool alive = true;
};

struct RpgEvent {
  std::string name;    // level_up / died / quest_completed / ...
  std::string detail;  // quest id / item id / npc id
};

class RpgWorld {
 public:
  RpgWorld();
  // Player lifecycle on the logic layer.
  Status create_player();
  bool has_player() const { return player_.valid(); }
  Result<PlayerState> player_state() const;
  // XP curve: xp_to_next(level) = 100 * level. Returns
  // levels gained.
  Result<std::int64_t> gain_xp(std::int64_t amount);
  static std::int64_t xp_to_next(std::int64_t level) { return 100 * level; }
  Status damage(std::int64_t amount);  // hp<=0: died event, alive=false
  Status heal(std::int64_t amount);    // dead: named rejection
  Status add_gold(std::int64_t amount);
  Status spend_gold(std::int64_t amount);  // insufficient: named rejection

  // Inventory (stack counts; remove beyond held rejects).
  Status add_item(const std::string& item, std::int64_t count);
  Status remove_item(const std::string& item, std::int64_t count);
  std::int64_t item_count(const std::string& item) const;

  // Quests.
  Status define_quest(QuestDef def);
  Result<QuestState> quest_state(const std::string& id) const;
  Result<std::int64_t> quest_progress(const std::string& id) const;
  Status accept_quest(const std::string& id);
  Status advance_quest(const std::string& id, std::int64_t units);
  Status turn_in_quest(const std::string& id);  // grants rewards once
  Status fail_quest(const std::string& id);

  // NPC interaction: dialogue key resolved from quest
  // state (offer / in_progress / ready / done / none).
  Result<std::string> interact(const std::string& npc_id) const;

  void set_flag(const std::string& flag, bool value);
  bool flag(const std::string& flag) const;

  std::vector<RpgEvent> drain_events();

  // Versioned save with FNV-1a checksum; load is
  // all-or-nothing (checksum/parse failure leaves the
  // world untouched).
  static constexpr std::uint32_t kRpgSaveVersion = 1;
  std::string serialize() const;
  Status deserialize(const std::string& text);

 private:
  struct QuestRuntime {
    QuestDef def;
    QuestState state = QuestState::Available;
    std::int64_t progress = 0;
  };
  Status set_player_field(const char* field, std::int64_t value);
  Result<std::int64_t> player_field(const char* field) const;

  LogicWorld logic_;
  EntityId player_{};
  std::map<std::string, std::int64_t> inventory_;
  std::map<std::string, QuestRuntime> quests_;
  std::map<std::string, bool> flags_;
  std::vector<RpgEvent> events_;
};

// --- Session / replication / authority contract (loopback) ---

enum class IntentKind : std::uint32_t {
  AcceptQuest = 0,
  AdvanceQuest = 1,
  TurnInQuest = 2,
  Interact = 3,
};

struct ClientIntent {
  std::uint64_t client_id = 0;
  std::uint64_t sequence = 0;  // per-client, strictly increasing
  IntentKind kind = IntentKind::Interact;
  std::string target;          // quest id / npc id
  std::int64_t units = 0;      // AdvanceQuest
};

struct Snapshot {
  std::uint64_t version = 0;   // host monotonic
  std::string state_text;      // RpgWorld::serialize()
  std::uint64_t state_hash = 0;
};

struct IntentAck {
  bool accepted = false;
  std::string rejection;  // named reason when not accepted
  std::string dialogue;   // Interact result
  Snapshot snapshot;      // authoritative state after intent
};

// Host = authority. One shared world (co-op contract
// shape); each joined client is bound to the player for
// intent authorization in this basic loop.
class RpgSessionHost {
 public:
  RpgWorld& world() { return world_; }
  const RpgWorld& world() const { return world_; }
  // Returns client_id (>0). Duplicate join of same name
  // is a named rejection.
  Result<std::uint64_t> join(const std::string& client_name);
  Status leave(std::uint64_t client_id);
  std::size_t client_count() const { return clients_.size(); }
  Snapshot snapshot() const;
  // Validates: known client, sequence strictly greater
  // than last seen (stale/duplicate named rejection),
  // then game rules on the authoritative world.
  IntentAck submit_intent(const ClientIntent& intent);

 private:
  RpgWorld world_;
  std::map<std::uint64_t, std::string> clients_;
  std::map<std::uint64_t, std::uint64_t> last_sequence_;
  std::uint64_t next_client_id_ = 1;
  std::uint64_t version_ = 0;
};

// Client replica: applies snapshots in version order;
// stale/out-of-order snapshot is a named rejection.
class RpgClientReplica {
 public:
  Status apply_snapshot(const Snapshot& snapshot);
  std::uint64_t applied_version() const { return applied_version_; }
  const RpgWorld& world() const { return world_; }
  // Content registration (quest definitions) before first
  // snapshot; state itself only arrives via snapshots.
  RpgWorld& world_mut() { return world_; }

 private:
  RpgWorld world_;
  std::uint64_t applied_version_ = 0;
  bool has_snapshot_ = false;
};

std::uint64_t rpg_state_hash(const std::string& state_text);

}  // namespace wf::framework
