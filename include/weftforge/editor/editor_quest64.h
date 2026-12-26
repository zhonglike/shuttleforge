#pragma once

// Shuttleforge editor step 14 (sixty-fourth cut,
// 2026-12-26): quest / dialogue editing, data layer.
// Quests carry an id, title, objective list
// (reach / collect / kill / dialogue / interact with
// per-type count rules), prerequisite quests (dangling
// references and prerequisite cycles refused by name)
// and rewards. Dialogue trees carry nodes, choices,
// conditions and jumps; a choice jumping to a missing
// node, a condition referencing a missing quest and
// a dialogue objective referencing a missing tree
// are named dangling-reference refusals, and nodes
// unreachable from the start node are reported (not
// silently dropped). Edits are transactional: a
// refused edit leaves the panel untouched, and
// removing a quest / dialogue still referenced
// elsewhere is refused by name. Serialization is a
// deterministic line format with percent-escaped
// strings; deserialize is strict, transactional and
// round-trips exactly.
//
// Caliber, in plain fields: executed=false
// everywhere. Nothing here runs a quest, plays a
// dialogue, grants a reward, or writes files;
// execute is refused by name. Header-only;
// real-window panel rendering and real quest /
// dialogue execution NOT_VERIFIED.

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace wf::editor::quest64 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealExecutionVerified = false;
inline constexpr std::size_t kMaxQuests = 1024;
inline constexpr std::size_t kMaxDialogues = 1024;
inline constexpr std::size_t kMaxObjectivesPerQuest = 64;
inline constexpr std::size_t kMaxPrerequisitesPerQuest = 32;
inline constexpr std::size_t kMaxRewardsPerQuest = 32;
inline constexpr std::size_t kMaxNodesPerDialogue = 512;
inline constexpr std::size_t kMaxChoicesPerNode = 16;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr std::size_t kMaxTitleBytes = 128;
inline constexpr std::size_t kMaxTextBytes = 1024;
inline constexpr std::size_t kMaxSpeakerBytes = 64;
inline constexpr std::size_t kMaxChoiceTextBytes = 256;
inline constexpr std::uint32_t kMaxObjectiveCount = 100000;
inline constexpr std::int64_t kMaxRewardAmount = 1000000000;

enum class ObjectiveType {
  Reach,
  Collect,
  Kill,
  Dialogue,
  Interact,
};

inline const char* objective_type_name(ObjectiveType type) {
  switch (type) {
    case ObjectiveType::Reach: return "reach";
    case ObjectiveType::Collect: return "collect";
    case ObjectiveType::Kill: return "kill";
    case ObjectiveType::Dialogue: return "dialogue";
    case ObjectiveType::Interact: return "interact";
  }
  return "unknown";
}

enum class RewardKind { Currency, Xp, Item };

inline const char* reward_kind_name(RewardKind kind) {
  switch (kind) {
    case RewardKind::Currency: return "currency";
    case RewardKind::Xp: return "xp";
    case RewardKind::Item: return "item";
  }
  return "unknown";
}

enum class ConditionKind {
  Always,
  QuestCompleted,
  HasItem,
  FlagSet,
};

inline const char* condition_kind_name(ConditionKind kind) {
  switch (kind) {
    case ConditionKind::Always: return "always";
    case ConditionKind::QuestCompleted:
      return "quest_completed";
    case ConditionKind::HasItem: return "has_item";
    case ConditionKind::FlagSet: return "flag_set";
  }
  return "unknown";
}

struct Objective {
  std::string id;
  ObjectiveType type = ObjectiveType::Reach;
  // Reach / collect / kill / interact: external target
  // id (place, item, enemy, object). Dialogue: id of
  // a dialogue tree in the same panel.
  std::string target_id;
  // Reach / dialogue / interact must be exactly 1;
  // collect / kill are counts in [1, kMaxObjectiveCount].
  std::uint32_t required_count = 1;
  bool operator==(const Objective& o) const {
    return id == o.id && type == o.type &&
           target_id == o.target_id &&
           required_count == o.required_count;
  }
};

struct Reward {
  RewardKind kind = RewardKind::Currency;
  std::int64_t amount = 0;
  // Required for Item rewards, must be empty otherwise.
  std::string item_id;
  bool operator==(const Reward& o) const {
    return kind == o.kind && amount == o.amount &&
           item_id == o.item_id;
  }
};

struct Quest {
  std::string id;
  std::string title;
  std::vector<Objective> objectives;
  std::vector<std::string> prerequisite_quest_ids;
  std::vector<Reward> rewards;
  bool operator==(const Quest& o) const {
    return id == o.id && title == o.title &&
           objectives == o.objectives &&
           prerequisite_quest_ids ==
               o.prerequisite_quest_ids &&
           rewards == o.rewards;
  }
};

struct Condition {
  ConditionKind kind = ConditionKind::Always;
  // QuestCompleted: quest id in this panel. HasItem /
  // FlagSet: external id. Always: must be empty.
  std::string ref_id;
  bool operator==(const Condition& o) const {
    return kind == o.kind && ref_id == o.ref_id;
  }
};

struct DialogueChoice {
  std::string id;
  std::string text;
  std::string next_node_id;
  Condition condition;
  bool operator==(const DialogueChoice& o) const {
    return id == o.id && text == o.text &&
           next_node_id == o.next_node_id &&
           condition == o.condition;
  }
};

struct DialogueNode {
  std::string id;
  std::string speaker;
  std::string text;
  std::vector<DialogueChoice> choices;
  // Terminal nodes end the conversation and must have
  // no choices; non-terminal nodes must offer at
  // least one.
  bool is_terminal = false;
  bool operator==(const DialogueNode& o) const {
    return id == o.id && speaker == o.speaker &&
           text == o.text && choices == o.choices &&
           is_terminal == o.is_terminal;
  }
};

struct DialogueTree {
  std::string id;
  // Optional owning quest; empty = standalone tree.
  std::string quest_id;
  std::string start_node_id;
  std::vector<DialogueNode> nodes;
  const DialogueNode* find_node(
      const std::string& node_id) const {
    for (const DialogueNode& node : nodes)
      if (node.id == node_id) return &node;
    return nullptr;
  }
  bool operator==(const DialogueTree& o) const {
    return id == o.id && quest_id == o.quest_id &&
           start_node_id == o.start_node_id &&
           nodes == o.nodes;
  }
};

struct QuestPanel {
  std::vector<Quest> quests;
  std::vector<DialogueTree> dialogues;
  // Plain caliber: authoring data only, no quest or
  // dialogue has been executed from it.
  bool executed = false;
  const Quest* find_quest(const std::string& id) const {
    for (const Quest& quest : quests)
      if (quest.id == id) return &quest;
    return nullptr;
  }
  const DialogueTree* find_dialogue(
      const std::string& id) const {
    for (const DialogueTree& tree : dialogues)
      if (tree.id == id) return &tree;
    return nullptr;
  }
  bool operator==(const QuestPanel& o) const {
    return quests == o.quests && dialogues == o.dialogues &&
           executed == o.executed;
  }
};

namespace detail {
inline bool valid_id(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline bool valid_text(const std::string& text,
                       std::size_t max_bytes) {
  if (text.empty() || text.size() > max_bytes) return false;
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
}  // namespace detail

inline std::string validate_objective(
    const Objective& objective, const std::string& quest_id) {
  const std::string where =
      "quest_id=" + quest_id + ":objective_id=" + objective.id;
  if (!detail::valid_id(objective.id))
    return "QuestObjectiveIdInvalid:quest_id=" + quest_id +
           ":objective_id=" + objective.id;
  if (!detail::valid_id(objective.target_id))
    return "QuestObjectiveTargetInvalid:" + where +
           ":target_id=" + objective.target_id;
  const bool single =
      objective.type == ObjectiveType::Reach ||
      objective.type == ObjectiveType::Dialogue ||
      objective.type == ObjectiveType::Interact;
  if (single && objective.required_count != 1)
    return "QuestObjectiveCountInvalid:" + where + ":type=" +
           objective_type_name(objective.type) +
           ":required_count=" +
           std::to_string(objective.required_count) +
           ":expected=1";
  if (!single &&
      (objective.required_count < 1 ||
       objective.required_count > kMaxObjectiveCount))
    return "QuestObjectiveCountInvalid:" + where + ":type=" +
           objective_type_name(objective.type) +
           ":required_count=" +
           std::to_string(objective.required_count) +
           ":range=1.." + std::to_string(kMaxObjectiveCount);
  return "";
}

inline std::string validate_reward(const Reward& reward,
                                   const std::string& quest_id) {
  const std::string where = "quest_id=" + quest_id;
  if (reward.amount < 1 || reward.amount > kMaxRewardAmount)
    return "QuestRewardAmountInvalid:" + where + ":kind=" +
           reward_kind_name(reward.kind) + ":amount=" +
           std::to_string(reward.amount) + ":range=1.." +
           std::to_string(kMaxRewardAmount);
  if (reward.kind == RewardKind::Item) {
    if (!detail::valid_id(reward.item_id))
      return "QuestRewardItemInvalid:" + where +
             ":item_id=" + reward.item_id;
  } else if (!reward.item_id.empty()) {
    return "QuestRewardItemNotApplicable:" + where +
           ":kind=" + reward_kind_name(reward.kind) +
           ":item_id=" + reward.item_id + ":expected=empty";
  }
  return "";
}

// Single-quest fields only; references to other quests
// / dialogues are checked in validate_panel.
inline std::string validate_quest(const Quest& quest) {
  if (!detail::valid_id(quest.id))
    return "QuestIdInvalid:id=" + quest.id;
  const std::string where = "quest_id=" + quest.id;
  if (!detail::valid_text(quest.title, kMaxTitleBytes))
    return "QuestTitleInvalid:" + where + ":title_bytes=" +
           std::to_string(quest.title.size()) + ":max=" +
           std::to_string(kMaxTitleBytes);
  if (quest.objectives.empty() ||
      quest.objectives.size() > kMaxObjectivesPerQuest)
    return "QuestObjectiveCountListInvalid:" + where +
           ":objectives=" +
           std::to_string(quest.objectives.size()) +
           ":range=1.." +
           std::to_string(kMaxObjectivesPerQuest);
  for (std::size_t i = 0; i < quest.objectives.size(); ++i) {
    const std::string err =
        validate_objective(quest.objectives[i], quest.id);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < quest.objectives.size();
         ++j)
      if (quest.objectives[j].id == quest.objectives[i].id)
        return "QuestObjectiveIdDuplicate:" + where +
               ":objective_id=" + quest.objectives[i].id;
  }
  if (quest.prerequisite_quest_ids.size() >
      kMaxPrerequisitesPerQuest)
    return "QuestPrerequisiteCountInvalid:" + where +
           ":prerequisites=" +
           std::to_string(quest.prerequisite_quest_ids.size()) +
           ":max=" + std::to_string(kMaxPrerequisitesPerQuest);
  for (std::size_t i = 0;
       i < quest.prerequisite_quest_ids.size(); ++i) {
    const std::string& prereq = quest.prerequisite_quest_ids[i];
    if (!detail::valid_id(prereq))
      return "QuestPrerequisiteIdInvalid:" + where +
             ":prerequisite_id=" + prereq;
    if (prereq == quest.id)
      return "QuestPrerequisiteSelf:" + where;
    for (std::size_t j = i + 1;
         j < quest.prerequisite_quest_ids.size(); ++j)
      if (quest.prerequisite_quest_ids[j] == prereq)
        return "QuestPrerequisiteDuplicate:" + where +
               ":prerequisite_id=" + prereq;
  }
  if (quest.rewards.size() > kMaxRewardsPerQuest)
    return "QuestRewardCountInvalid:" + where + ":rewards=" +
           std::to_string(quest.rewards.size()) + ":max=" +
           std::to_string(kMaxRewardsPerQuest);
  for (const Reward& reward : quest.rewards) {
    const std::string err = validate_reward(reward, quest.id);
    if (!err.empty()) return err;
  }
  return "";
}

inline std::string validate_condition(
    const Condition& condition, const std::string& where) {
  if (condition.kind == ConditionKind::Always) {
    if (!condition.ref_id.empty())
      return "DialogueConditionRefNotApplicable:" + where +
             ":kind=always:ref_id=" + condition.ref_id +
             ":expected=empty";
    return "";
  }
  if (!detail::valid_id(condition.ref_id))
    return "DialogueConditionRefInvalid:" + where + ":kind=" +
           condition_kind_name(condition.kind) +
           ":ref_id=" + condition.ref_id;
  return "";
}

// Single-tree fields plus in-tree jump targets;
// quest references are checked in validate_panel.
inline std::string validate_dialogue(const DialogueTree& tree) {
  if (!detail::valid_id(tree.id))
    return "DialogueIdInvalid:id=" + tree.id;
  const std::string where = "dialogue_id=" + tree.id;
  if (!tree.quest_id.empty() && !detail::valid_id(tree.quest_id))
    return "DialogueQuestIdInvalid:" + where +
           ":quest_id=" + tree.quest_id;
  if (tree.nodes.empty() ||
      tree.nodes.size() > kMaxNodesPerDialogue)
    return "DialogueNodeCountInvalid:" + where + ":nodes=" +
           std::to_string(tree.nodes.size()) + ":range=1.." +
           std::to_string(kMaxNodesPerDialogue);
  if (tree.find_node(tree.start_node_id) == nullptr)
    return "DialogueStartNodeUnknown:" + where +
           ":start_node_id=" + tree.start_node_id;
  for (std::size_t i = 0; i < tree.nodes.size(); ++i) {
    const DialogueNode& node = tree.nodes[i];
    const std::string node_where =
        where + ":node_id=" + node.id;
    if (!detail::valid_id(node.id))
      return "DialogueNodeIdInvalid:" + where +
             ":node_id=" + node.id;
    for (std::size_t j = i + 1; j < tree.nodes.size(); ++j)
      if (tree.nodes[j].id == node.id)
        return "DialogueNodeIdDuplicate:" + node_where;
    if (!detail::valid_text(node.speaker, kMaxSpeakerBytes))
      return "DialogueSpeakerInvalid:" + node_where;
    if (!detail::valid_text(node.text, kMaxTextBytes))
      return "DialogueTextInvalid:" + node_where +
             ":text_bytes=" + std::to_string(node.text.size()) +
             ":max=" + std::to_string(kMaxTextBytes);
    if (node.is_terminal && !node.choices.empty())
      return "DialogueTerminalNodeHasChoices:" + node_where +
             ":choices=" + std::to_string(node.choices.size());
    if (!node.is_terminal && node.choices.empty())
      return "DialogueNodeNoChoices:" + node_where +
             ":expected=choices_or_terminal";
    if (node.choices.size() > kMaxChoicesPerNode)
      return "DialogueChoiceCountInvalid:" + node_where +
             ":choices=" + std::to_string(node.choices.size()) +
             ":max=" + std::to_string(kMaxChoicesPerNode);
    for (std::size_t c = 0; c < node.choices.size(); ++c) {
      const DialogueChoice& choice = node.choices[c];
      const std::string choice_where =
          node_where + ":choice_id=" + choice.id;
      if (!detail::valid_id(choice.id))
        return "DialogueChoiceIdInvalid:" + node_where +
               ":choice_id=" + choice.id;
      for (std::size_t d = c + 1; d < node.choices.size(); ++d)
        if (node.choices[d].id == choice.id)
          return "DialogueChoiceIdDuplicate:" + choice_where;
      if (!detail::valid_text(choice.text,
                              kMaxChoiceTextBytes))
        return "DialogueChoiceTextInvalid:" + choice_where;
      if (tree.find_node(choice.next_node_id) == nullptr)
        return "DialogueJumpDangling:" + choice_where +
               ":next_node_id=" + choice.next_node_id;
      const std::string err =
          validate_condition(choice.condition, choice_where);
      if (!err.empty()) return err;
    }
  }
  return "";
}

namespace detail {
// Iterative DFS over prerequisite edges; returns the
// id of a quest found on a cycle, or "" if acyclic.
inline std::string prerequisite_cycle_member(
    const QuestPanel& panel) {
  // state: 0 unvisited, 1 on stack, 2 done.
  std::vector<int> state(panel.quests.size(), 0);
  const auto index_of = [&panel](const std::string& id) {
    for (std::size_t i = 0; i < panel.quests.size(); ++i)
      if (panel.quests[i].id == id) return i;
    return panel.quests.size();
  };
  for (std::size_t root = 0; root < panel.quests.size();
       ++root) {
    if (state[root] != 0) continue;
    // Explicit stack of (quest index, next prereq slot).
    std::vector<std::pair<std::size_t, std::size_t>> stack;
    stack.push_back({root, 0});
    state[root] = 1;
    while (!stack.empty()) {
      std::pair<std::size_t, std::size_t>& top = stack.back();
      const Quest& quest = panel.quests[top.first];
      if (top.second >= quest.prerequisite_quest_ids.size()) {
        state[top.first] = 2;
        stack.pop_back();
        continue;
      }
      const std::string& prereq =
          quest.prerequisite_quest_ids[top.second++];
      const std::size_t next = index_of(prereq);
      if (next == panel.quests.size()) continue;  // dangling,
      // reported by validate_panel before cycle check.
      if (state[next] == 1) return panel.quests[next].id;
      if (state[next] == 0) {
        state[next] = 1;
        stack.push_back({next, 0});
      }
    }
  }
  return "";
}
}  // namespace detail

// Whole-panel validation: every quest and dialogue,
// duplicate ids, dangling prerequisite / dialogue
// objective / owning quest / condition references,
// and prerequisite cycles.
inline std::string validate_panel(const QuestPanel& panel) {
  if (panel.executed)
    return "QuestExecutedInDataLayer:executed=true:"
           "expected=false";
  if (panel.quests.size() > kMaxQuests)
    return "QuestCountInvalid:count=" +
           std::to_string(panel.quests.size()) + ":max=" +
           std::to_string(kMaxQuests);
  if (panel.dialogues.size() > kMaxDialogues)
    return "DialogueCountInvalid:count=" +
           std::to_string(panel.dialogues.size()) + ":max=" +
           std::to_string(kMaxDialogues);
  for (std::size_t i = 0; i < panel.quests.size(); ++i) {
    const std::string err = validate_quest(panel.quests[i]);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.quests.size(); ++j)
      if (panel.quests[j].id == panel.quests[i].id)
        return "QuestIdDuplicate:id=" + panel.quests[i].id;
  }
  for (std::size_t i = 0; i < panel.dialogues.size(); ++i) {
    const std::string err =
        validate_dialogue(panel.dialogues[i]);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.dialogues.size();
         ++j)
      if (panel.dialogues[j].id == panel.dialogues[i].id)
        return "DialogueIdDuplicate:id=" +
               panel.dialogues[i].id;
  }
  for (const Quest& quest : panel.quests) {
    for (const std::string& prereq :
         quest.prerequisite_quest_ids)
      if (panel.find_quest(prereq) == nullptr)
        return "QuestPrerequisiteUnknown:quest_id=" + quest.id +
               ":prerequisite_id=" + prereq;
    for (const Objective& objective : quest.objectives)
      if (objective.type == ObjectiveType::Dialogue &&
          panel.find_dialogue(objective.target_id) == nullptr)
        return "QuestObjectiveDialogueUnknown:quest_id=" +
               quest.id + ":objective_id=" + objective.id +
               ":target_id=" + objective.target_id;
  }
  const std::string cycle =
      detail::prerequisite_cycle_member(panel);
  if (!cycle.empty())
    return "QuestPrerequisiteCycle:quest_id=" + cycle;
  for (const DialogueTree& tree : panel.dialogues) {
    if (!tree.quest_id.empty() &&
        panel.find_quest(tree.quest_id) == nullptr)
      return "DialogueQuestUnknown:dialogue_id=" + tree.id +
             ":quest_id=" + tree.quest_id;
    for (const DialogueNode& node : tree.nodes)
      for (const DialogueChoice& choice : node.choices)
        if (choice.condition.kind ==
                ConditionKind::QuestCompleted &&
            panel.find_quest(choice.condition.ref_id) ==
                nullptr)
          return "DialogueConditionQuestUnknown:dialogue_id=" +
                 tree.id + ":node_id=" + node.id +
                 ":choice_id=" + choice.id +
                 ":ref_id=" + choice.condition.ref_id;
  }
  return "";
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string add_quest(QuestPanel* panel,
                             const Quest& quest) {
  QuestPanel next = *panel;
  next.quests.push_back(quest);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_quest(QuestPanel* panel,
                                const Quest& quest) {
  QuestPanel next = *panel;
  bool found = false;
  for (Quest& entry : next.quests)
    if (entry.id == quest.id) {
      entry = quest;
      found = true;
    }
  if (!found) return "QuestUnknown:id=" + quest.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
// Removing a quest still referenced as a prerequisite,
// a dialogue owner or a dialogue condition is refused
// by name; there is no silent cascade.
inline std::string remove_quest(QuestPanel* panel,
                                const std::string& id) {
  if (panel->find_quest(id) == nullptr)
    return "QuestUnknown:id=" + id;
  for (const Quest& quest : panel->quests)
    for (const std::string& prereq :
         quest.prerequisite_quest_ids)
      if (prereq == id)
        return "QuestInUseAsPrerequisite:id=" + id +
               ":quest_id=" + quest.id;
  for (const DialogueTree& tree : panel->dialogues) {
    if (tree.quest_id == id)
      return "QuestInUseByDialogue:id=" + id +
             ":dialogue_id=" + tree.id;
    for (const DialogueNode& node : tree.nodes)
      for (const DialogueChoice& choice : node.choices)
        if (choice.condition.kind ==
                ConditionKind::QuestCompleted &&
            choice.condition.ref_id == id)
          return "QuestInUseByCondition:id=" + id +
                 ":dialogue_id=" + tree.id +
                 ":node_id=" + node.id +
                 ":choice_id=" + choice.id;
  }
  QuestPanel next = *panel;
  std::vector<Quest> kept;
  for (const Quest& entry : next.quests)
    if (entry.id != id) kept.push_back(entry);
  next.quests = kept;
  *panel = next;
  return "";
}
inline std::string add_dialogue(QuestPanel* panel,
                                const DialogueTree& tree) {
  QuestPanel next = *panel;
  next.dialogues.push_back(tree);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_dialogue(QuestPanel* panel,
                                   const DialogueTree& tree) {
  QuestPanel next = *panel;
  bool found = false;
  for (DialogueTree& entry : next.dialogues)
    if (entry.id == tree.id) {
      entry = tree;
      found = true;
    }
  if (!found) return "DialogueUnknown:id=" + tree.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_dialogue(QuestPanel* panel,
                                   const std::string& id) {
  if (panel->find_dialogue(id) == nullptr)
    return "DialogueUnknown:id=" + id;
  for (const Quest& quest : panel->quests)
    for (const Objective& objective : quest.objectives)
      if (objective.type == ObjectiveType::Dialogue &&
          objective.target_id == id)
        return "DialogueInUseByObjective:id=" + id +
               ":quest_id=" + quest.id +
               ":objective_id=" + objective.id;
  QuestPanel next = *panel;
  std::vector<DialogueTree> kept;
  for (const DialogueTree& entry : next.dialogues)
    if (entry.id != id) kept.push_back(entry);
  next.dialogues = kept;
  *panel = next;
  return "";
}

struct DialogueReport {
  std::string error;
  std::size_t reachable_nodes = 0;
  std::vector<std::string> unreachable_node_ids;
  std::size_t terminal_nodes = 0;
  bool executed = false;
  bool ok() const { return error.empty(); }
};

// Reachability report for one tree: BFS from the
// start node over choice jumps. Unreachable nodes
// are reported by id in authored order, not refused
// and not dropped.
inline DialogueReport report_dialogue(const QuestPanel& panel,
                                      const std::string& id) {
  DialogueReport report;
  const std::string err = validate_panel(panel);
  if (!err.empty()) {
    report.error = err;
    return report;
  }
  const DialogueTree* tree = panel.find_dialogue(id);
  if (tree == nullptr) {
    report.error = "DialogueUnknown:id=" + id;
    return report;
  }
  std::vector<std::string> queue{tree->start_node_id};
  std::vector<std::string> seen;
  while (!queue.empty()) {
    const std::string current = queue.back();
    queue.pop_back();
    bool known = false;
    for (const std::string& entry : seen)
      if (entry == current) known = true;
    if (known) continue;
    seen.push_back(current);
    const DialogueNode* node = tree->find_node(current);
    if (node == nullptr) continue;  // validated above
    for (const DialogueChoice& choice : node->choices)
      queue.push_back(choice.next_node_id);
  }
  report.reachable_nodes = seen.size();
  for (const DialogueNode& node : tree->nodes) {
    if (node.is_terminal) ++report.terminal_nodes;
    bool known = false;
    for (const std::string& entry : seen)
      if (entry == node.id) known = true;
    if (!known) report.unreachable_node_ids.push_back(node.id);
  }
  return report;
}

// ---- Deterministic serialization -------------------
// Line format, fields in fixed order, strings
// percent-escaped (empty string is "~", a literal
// '~' escapes to %7E). Same panel always serializes
// to the same bytes; deserialize is strict about
// structure and transactional on the target panel.

namespace detail {
inline std::string escape(const std::string& value) {
  if (value.empty()) return "~";
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (unsigned char c : value) {
    const bool plain = (c >= 'a' && c <= 'z') ||
                       (c >= 'A' && c <= 'Z') ||
                       (c >= '0' && c <= '9') || c == '_' ||
                       c == '-' || c == '.';
    if (plain) {
      out += static_cast<char>(c);
    } else {
      out += '%';
      out += hex[c >> 4];
      out += hex[c & 0x0f];
    }
  }
  return out;
}
inline bool unescape(const std::string& value,
                     std::string* out) {
  if (value == "~") {
    *out = "";
    return true;
  }
  std::string result;
  for (std::size_t i = 0; i < value.size(); ++i) {
    if (value[i] != '%') {
      result += value[i];
      continue;
    }
    if (i + 2 >= value.size()) return false;
    const auto digit = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      return -1;
    };
    const int hi = digit(value[i + 1]);
    const int lo = digit(value[i + 2]);
    if (hi < 0 || lo < 0) return false;
    result += static_cast<char>(hi * 16 + lo);
    i += 2;
  }
  *out = result;
  return true;
}
inline std::vector<std::string> split_lines(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t start = 0;
  while (start < text.size()) {
    const std::size_t end = text.find('\n', start);
    if (end == std::string::npos) {
      lines.push_back(text.substr(start));
      break;
    }
    lines.push_back(text.substr(start, end - start));
    start = end + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t start = 0;
  while (start <= line.size()) {
    const std::size_t end = line.find(' ', start);
    if (end == std::string::npos) {
      fields.push_back(line.substr(start));
      break;
    }
    fields.push_back(line.substr(start, end - start));
    start = end + 1;
  }
  return fields;
}
// Reads key=value fields after the leading tag;
// returns false on any shape mismatch.
inline bool field_value(const std::vector<std::string>& fields,
                        std::size_t index, const char* key,
                        std::string* value) {
  if (index >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[index].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[index].substr(prefix.size());
  return true;
}
inline bool parse_u64(const std::string& text,
                      std::uint64_t* value) {
  if (text.empty() || text.size() > 18) return false;
  std::uint64_t result = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    result = result * 10 + static_cast<std::uint64_t>(c - '0');
  }
  *value = result;
  return true;
}
inline bool parse_i64(const std::string& text,
                      std::int64_t* value) {
  if (text.empty()) return false;
  const bool negative = text[0] == '-';
  std::uint64_t magnitude = 0;
  if (!parse_u64(text.substr(negative ? 1 : 0), &magnitude))
    return false;
  *value = negative ? -static_cast<std::int64_t>(magnitude)
                    : static_cast<std::int64_t>(magnitude);
  return true;
}
inline bool objective_type_from(const std::string& name,
                                ObjectiveType* type) {
  if (name == "reach") *type = ObjectiveType::Reach;
  else if (name == "collect") *type = ObjectiveType::Collect;
  else if (name == "kill") *type = ObjectiveType::Kill;
  else if (name == "dialogue") *type = ObjectiveType::Dialogue;
  else if (name == "interact") *type = ObjectiveType::Interact;
  else return false;
  return true;
}
inline bool reward_kind_from(const std::string& name,
                             RewardKind* kind) {
  if (name == "currency") *kind = RewardKind::Currency;
  else if (name == "xp") *kind = RewardKind::Xp;
  else if (name == "item") *kind = RewardKind::Item;
  else return false;
  return true;
}
inline bool condition_kind_from(const std::string& name,
                                ConditionKind* kind) {
  if (name == "always") *kind = ConditionKind::Always;
  else if (name == "quest_completed")
    *kind = ConditionKind::QuestCompleted;
  else if (name == "has_item") *kind = ConditionKind::HasItem;
  else if (name == "flag_set") *kind = ConditionKind::FlagSet;
  else return false;
  return true;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool executed = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_panel(const QuestPanel& panel) {
  SerializeResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  std::string& out = result.text;
  out += "quest64-panel v1\n";
  out += "executed=false\n";
  out += "quests=" + std::to_string(panel.quests.size()) + "\n";
  for (const Quest& quest : panel.quests) {
    out += "quest id=" + detail::escape(quest.id) +
           " title=" + detail::escape(quest.title) +
           " objectives=" +
           std::to_string(quest.objectives.size()) +
           " prerequisites=" +
           std::to_string(quest.prerequisite_quest_ids.size()) +
           " rewards=" + std::to_string(quest.rewards.size()) +
           "\n";
    for (const Objective& objective : quest.objectives)
      out += "objective id=" + detail::escape(objective.id) +
             " type=" + objective_type_name(objective.type) +
             " target=" + detail::escape(objective.target_id) +
             " count=" +
             std::to_string(objective.required_count) + "\n";
    for (const std::string& prereq :
         quest.prerequisite_quest_ids)
      out += "prerequisite id=" + detail::escape(prereq) + "\n";
    for (const Reward& reward : quest.rewards)
      out += std::string("reward kind=") +
             reward_kind_name(reward.kind) + " amount=" +
             std::to_string(reward.amount) + " item=" +
             detail::escape(reward.item_id) + "\n";
  }
  out += "dialogues=" + std::to_string(panel.dialogues.size()) +
         "\n";
  for (const DialogueTree& tree : panel.dialogues) {
    out += "dialogue id=" + detail::escape(tree.id) +
           " quest=" + detail::escape(tree.quest_id) +
           " start=" + detail::escape(tree.start_node_id) +
           " nodes=" + std::to_string(tree.nodes.size()) + "\n";
    for (const DialogueNode& node : tree.nodes) {
      out += "node id=" + detail::escape(node.id) +
             " speaker=" + detail::escape(node.speaker) +
             " terminal=" + (node.is_terminal ? "1" : "0") +
             " choices=" + std::to_string(node.choices.size()) +
             " text=" + detail::escape(node.text) + "\n";
      for (const DialogueChoice& choice : node.choices)
        out += "choice id=" + detail::escape(choice.id) +
               " next=" + detail::escape(choice.next_node_id) +
               " cond_kind=" +
               condition_kind_name(choice.condition.kind) +
               " cond_ref=" +
               detail::escape(choice.condition.ref_id) +
               " text=" + detail::escape(choice.text) + "\n";
    }
  }
  return result;
}

// Strict, transactional parse: on any refusal the
// target panel is left untouched.
inline std::string deserialize_panel(const std::string& text,
                                     QuestPanel* panel) {
  const std::vector<std::string> lines =
      detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string("QuestDeserializeInvalid:line=") +
           std::to_string(cursor + 1) + ":reason=" + reason;
  };
  const auto next_fields =
      [&lines, &cursor](const char* tag,
                        std::size_t field_count,
                        std::vector<std::string>* fields) {
        if (cursor >= lines.size()) return false;
        *fields = detail::split_fields(lines[cursor]);
        if (fields->size() != field_count + 1 ||
            (*fields)[0] != tag)
          return false;
        ++cursor;
        return true;
      };
  if (lines.size() < 3 || lines[0] != "quest64-panel v1")
    return "QuestDeserializeInvalid:line=1:reason=header";
  if (lines[1] != "executed=false")
    return "QuestDeserializeInvalid:line=2:reason="
           "executed_not_false";
  cursor = 2;
  QuestPanel next;
  std::vector<std::string> fields;
  std::string value;
  std::uint64_t count = 0;
  // quests=<n> is a bare key=value line, no tag.
  {
    if (cursor >= lines.size() ||
        lines[cursor].compare(0, 7, "quests=") != 0 ||
        !detail::parse_u64(lines[cursor].substr(7), &count))
      return fail("quests_count");
    ++cursor;
  }
  for (std::uint64_t q = 0; q < count; ++q) {
    Quest quest;
    std::uint64_t objectives = 0, prerequisites = 0, rewards = 0;
    if (!next_fields("quest", 5, &fields) ||
        !detail::field_value(fields, 1, "id", &value) ||
        !detail::unescape(value, &quest.id) ||
        !detail::field_value(fields, 2, "title", &value) ||
        !detail::unescape(value, &quest.title) ||
        !detail::field_value(fields, 3, "objectives", &value) ||
        !detail::parse_u64(value, &objectives) ||
        !detail::field_value(fields, 4, "prerequisites",
                             &value) ||
        !detail::parse_u64(value, &prerequisites) ||
        !detail::field_value(fields, 5, "rewards", &value) ||
        !detail::parse_u64(value, &rewards))
      return fail("quest_line");
    for (std::uint64_t i = 0; i < objectives; ++i) {
      Objective objective;
      std::uint64_t required = 0;
      if (!next_fields("objective", 4, &fields) ||
          !detail::field_value(fields, 1, "id", &value) ||
          !detail::unescape(value, &objective.id) ||
          !detail::field_value(fields, 2, "type", &value) ||
          !detail::objective_type_from(value, &objective.type) ||
          !detail::field_value(fields, 3, "target", &value) ||
          !detail::unescape(value, &objective.target_id) ||
          !detail::field_value(fields, 4, "count", &value) ||
          !detail::parse_u64(value, &required) ||
          required > 0xffffffffull)
        return fail("objective_line");
      objective.required_count =
          static_cast<std::uint32_t>(required);
      quest.objectives.push_back(objective);
    }
    for (std::uint64_t i = 0; i < prerequisites; ++i) {
      std::string prereq;
      if (!next_fields("prerequisite", 1, &fields) ||
          !detail::field_value(fields, 1, "id", &value) ||
          !detail::unescape(value, &prereq))
        return fail("prerequisite_line");
      quest.prerequisite_quest_ids.push_back(prereq);
    }
    for (std::uint64_t i = 0; i < rewards; ++i) {
      Reward reward;
      if (!next_fields("reward", 3, &fields) ||
          !detail::field_value(fields, 1, "kind", &value) ||
          !detail::reward_kind_from(value, &reward.kind) ||
          !detail::field_value(fields, 2, "amount", &value) ||
          !detail::parse_i64(value, &reward.amount) ||
          !detail::field_value(fields, 3, "item", &value) ||
          !detail::unescape(value, &reward.item_id))
        return fail("reward_line");
      quest.rewards.push_back(reward);
    }
    next.quests.push_back(quest);
  }
  {
    if (cursor >= lines.size() ||
        lines[cursor].compare(0, 10, "dialogues=") != 0 ||
        !detail::parse_u64(lines[cursor].substr(10), &count))
      return fail("dialogues_count");
    ++cursor;
  }
  for (std::uint64_t d = 0; d < count; ++d) {
    DialogueTree tree;
    std::uint64_t nodes = 0;
    if (!next_fields("dialogue", 4, &fields) ||
        !detail::field_value(fields, 1, "id", &value) ||
        !detail::unescape(value, &tree.id) ||
        !detail::field_value(fields, 2, "quest", &value) ||
        !detail::unescape(value, &tree.quest_id) ||
        !detail::field_value(fields, 3, "start", &value) ||
        !detail::unescape(value, &tree.start_node_id) ||
        !detail::field_value(fields, 4, "nodes", &value) ||
        !detail::parse_u64(value, &nodes))
      return fail("dialogue_line");
    for (std::uint64_t n = 0; n < nodes; ++n) {
      DialogueNode node;
      std::uint64_t choices = 0;
      std::string terminal;
      if (!next_fields("node", 5, &fields) ||
          !detail::field_value(fields, 1, "id", &value) ||
          !detail::unescape(value, &node.id) ||
          !detail::field_value(fields, 2, "speaker", &value) ||
          !detail::unescape(value, &node.speaker) ||
          !detail::field_value(fields, 3, "terminal",
                               &terminal) ||
          (terminal != "0" && terminal != "1") ||
          !detail::field_value(fields, 4, "choices", &value) ||
          !detail::parse_u64(value, &choices) ||
          !detail::field_value(fields, 5, "text", &value) ||
          !detail::unescape(value, &node.text))
        return fail("node_line");
      node.is_terminal = terminal == "1";
      for (std::uint64_t c = 0; c < choices; ++c) {
        DialogueChoice choice;
        if (!next_fields("choice", 5, &fields) ||
            !detail::field_value(fields, 1, "id", &value) ||
            !detail::unescape(value, &choice.id) ||
            !detail::field_value(fields, 2, "next", &value) ||
            !detail::unescape(value, &choice.next_node_id) ||
            !detail::field_value(fields, 3, "cond_kind",
                                 &value) ||
            !detail::condition_kind_from(
                value, &choice.condition.kind) ||
            !detail::field_value(fields, 4, "cond_ref",
                                 &value) ||
            !detail::unescape(value, &choice.condition.ref_id) ||
            !detail::field_value(fields, 5, "text", &value) ||
            !detail::unescape(value, &choice.text))
          return fail("choice_line");
        node.choices.push_back(choice);
      }
      tree.nodes.push_back(node);
    }
    next.dialogues.push_back(tree);
  }
  if (cursor != lines.size()) return fail("trailing_lines");
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

// Executing quests / dialogues is outside the data
// layer and is refused by name.
inline std::string execute(const QuestPanel& panel) {
  return "QuestExecutionRefused:executed=" +
         std::string(panel.executed ? "true" : "false") +
         ":quests=" + std::to_string(panel.quests.size()) +
         ":dialogues=" + std::to_string(panel.dialogues.size()) +
         ":real_execution=NOT_VERIFIED";
}

inline std::string describe_panel(const QuestPanel& panel) {
  std::size_t objectives = 0, nodes = 0;
  for (const Quest& quest : panel.quests)
    objectives += quest.objectives.size();
  for (const DialogueTree& tree : panel.dialogues)
    nodes += tree.nodes.size();
  return "QuestPanel quests=" +
         std::to_string(panel.quests.size()) +
         " objectives=" + std::to_string(objectives) +
         " dialogues=" + std::to_string(panel.dialogues.size()) +
         " nodes=" + std::to_string(nodes) +
         " executed=false"
         " real_window=NOT_VERIFIED"
         " real_execution=NOT_VERIFIED";
}

}  // namespace wf::editor::quest64
