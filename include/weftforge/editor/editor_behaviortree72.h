#pragma once

// Shuttleforge editor step 22 (seventy-second cut,
// 2026-12-26): behaviour tree panel, data layer.
// Selector / sequence / decorator / leaf nodes are
// authored as a tree over a typed blackboard:
// child-count constraints per node type, decorator
// parameters checked against the decorator kind,
// blackboard keys checked for existence, type and
// write access, and the graph checked for unknown
// children, shared children, cycles and nodes
// unreachable from the root, all refused by name.
//
// Authoring may pass through a draft state (nodes
// not yet attached under the root); edits validate
// the graph shape, while validate_panel is the
// strict whole-tree check that reporting,
// serialisation and any execution request require.
// A cycle is refused at edit time, never drafted.
//
// Caliber, in plain fields: executed=false
// everywhere. Nothing here ticks a node, runs an
// action or reads a live blackboard; execute_tree
// and tick_node are refused by name. Header-only;
// real-window panel rendering and real behaviour
// execution NOT_VERIFIED.

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace wf::editor::behaviortree72 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealExecutionVerified = false;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr std::size_t kMaxNodes = 512;
inline constexpr std::size_t kMaxBlackboardKeys = 128;
inline constexpr std::size_t kMaxChildren = 32;
inline constexpr std::size_t kMaxDepth = 32;
inline constexpr int kMaxRepeatCount = 1000;
inline constexpr int kMaxCooldownMs = 60000;
inline constexpr int kMaxTimeoutMs = 60000;

enum class NodeType { Selector, Sequence, Decorator, Leaf };

inline const char* node_type_name(NodeType type) {
  switch (type) {
    case NodeType::Selector: return "selector";
    case NodeType::Sequence: return "sequence";
    case NodeType::Decorator: return "decorator";
    case NodeType::Leaf: return "leaf";
  }
  return "unknown";
}

enum class DecoratorKind {
  None,
  Inverter,
  Repeater,
  Cooldown,
  Timeout,
  ForceSuccess,
  ForceFailure
};

inline const char* decorator_kind_name(DecoratorKind kind) {
  switch (kind) {
    case DecoratorKind::None: return "none";
    case DecoratorKind::Inverter: return "inverter";
    case DecoratorKind::Repeater: return "repeater";
    case DecoratorKind::Cooldown: return "cooldown";
    case DecoratorKind::Timeout: return "timeout";
    case DecoratorKind::ForceSuccess: return "force_success";
    case DecoratorKind::ForceFailure: return "force_failure";
  }
  return "unknown";
}

enum class LeafKind { None, Action, Condition };

inline const char* leaf_kind_name(LeafKind kind) {
  switch (kind) {
    case LeafKind::None: return "none";
    case LeafKind::Action: return "action";
    case LeafKind::Condition: return "condition";
  }
  return "unknown";
}

enum class BlackboardType {
  None,
  Bool,
  Int,
  Float,
  String,
  Vec3,
  Entity
};

inline const char* blackboard_type_name(BlackboardType type) {
  switch (type) {
    case BlackboardType::None: return "none";
    case BlackboardType::Bool: return "bool";
    case BlackboardType::Int: return "int";
    case BlackboardType::Float: return "float";
    case BlackboardType::String: return "string";
    case BlackboardType::Vec3: return "vec3";
    case BlackboardType::Entity: return "entity";
  }
  return "unknown";
}

enum class BlackboardAccess { None, Read, Write, ReadWrite };

inline const char* blackboard_access_name(
    BlackboardAccess access) {
  switch (access) {
    case BlackboardAccess::None: return "none";
    case BlackboardAccess::Read: return "read";
    case BlackboardAccess::Write: return "write";
    case BlackboardAccess::ReadWrite: return "read_write";
  }
  return "unknown";
}

struct BlackboardEntry {
  std::string key;
  BlackboardType type = BlackboardType::Bool;
  bool writable = true;
  bool operator==(const BlackboardEntry& o) const {
    return key == o.key && type == o.type &&
           writable == o.writable;
  }
};

// One authored node. Fields that do not apply to
// the node type must stay at their empty / none /
// zero defaults; validation refuses leftovers by
// name instead of ignoring them.
struct TreeNode {
  std::string node_id;
  NodeType type = NodeType::Leaf;
  DecoratorKind decorator_kind = DecoratorKind::None;
  LeafKind leaf_kind = LeafKind::None;
  // Action id for an action leaf, condition id for
  // a condition leaf, empty for every other node.
  std::string leaf_ref;
  // Child node ids in authored order; order is the
  // evaluation order a runtime would use.
  std::vector<std::string> children;
  int repeat_count = 0;
  int cooldown_ms = 0;
  int timeout_ms = 0;
  std::string blackboard_key;
  BlackboardType blackboard_type = BlackboardType::None;
  BlackboardAccess blackboard_access = BlackboardAccess::None;
  bool operator==(const TreeNode& o) const {
    return node_id == o.node_id && type == o.type &&
           decorator_kind == o.decorator_kind &&
           leaf_kind == o.leaf_kind && leaf_ref == o.leaf_ref &&
           children == o.children &&
           repeat_count == o.repeat_count &&
           cooldown_ms == o.cooldown_ms &&
           timeout_ms == o.timeout_ms &&
           blackboard_key == o.blackboard_key &&
           blackboard_type == o.blackboard_type &&
           blackboard_access == o.blackboard_access;
  }
};

struct BehaviorTreePanel {
  std::string tree_id = "npc_brain";
  std::string root_id;
  // Sorted by node_id; child order lives in each
  // node's children list, not in this order.
  std::vector<TreeNode> nodes;
  // Sorted by key.
  std::vector<BlackboardEntry> blackboard;
  // Plain caliber: authoring data only. This layer
  // never executes the tree.
  bool executed = false;
  const TreeNode* find_node(const std::string& node_id) const {
    for (const TreeNode& node : nodes)
      if (node.node_id == node_id) return &node;
    return nullptr;
  }
  const BlackboardEntry* find_key(const std::string& key) const {
    for (const BlackboardEntry& entry : blackboard)
      if (entry.key == key) return &entry;
    return nullptr;
  }
  bool operator==(const BehaviorTreePanel& o) const {
    return tree_id == o.tree_id && root_id == o.root_id &&
           nodes == o.nodes && blackboard == o.blackboard &&
           executed == o.executed;
  }
};

inline BehaviorTreePanel default_panel() {
  BehaviorTreePanel panel;
  panel.root_id = "root_sel";
  const auto key = [&panel](const char* name,
                            BlackboardType type, bool writable) {
    BlackboardEntry entry;
    entry.key = name;
    entry.type = type;
    entry.writable = writable;
    panel.blackboard.push_back(entry);
  };
  key("alert_level", BlackboardType::Int, true);
  key("has_target", BlackboardType::Bool, true);
  key("health", BlackboardType::Float, false);
  key("home_position", BlackboardType::Vec3, false);
  key("state_name", BlackboardType::String, true);
  key("target_entity", BlackboardType::Entity, true);
  const auto leaf = [&panel](const char* id, LeafKind kind,
                             const char* ref, const char* bb_key,
                             BlackboardType bb_type) {
    TreeNode node;
    node.node_id = id;
    node.type = NodeType::Leaf;
    node.leaf_kind = kind;
    node.leaf_ref = ref;
    node.blackboard_key = bb_key;
    node.blackboard_type = bb_type;
    node.blackboard_access =
        bb_key[0] == '\0' ? BlackboardAccess::None
                          : BlackboardAccess::Read;
    panel.nodes.push_back(node);
  };
  leaf("act_attack", LeafKind::Action, "attack_target",
       "target_entity", BlackboardType::Entity);
  leaf("act_move_home", LeafKind::Action, "move_to_home",
       "home_position", BlackboardType::Vec3);
  leaf("act_patrol", LeafKind::Action, "patrol_route", "",
       BlackboardType::None);
  leaf("cond_has_target", LeafKind::Condition,
       "has_target_check", "has_target", BlackboardType::Bool);
  TreeNode cooldown;
  cooldown.node_id = "dec_cooldown";
  cooldown.type = NodeType::Decorator;
  cooldown.decorator_kind = DecoratorKind::Cooldown;
  cooldown.cooldown_ms = 5000;
  cooldown.children = {"act_attack"};
  panel.nodes.push_back(cooldown);
  TreeNode root;
  root.node_id = "root_sel";
  root.type = NodeType::Selector;
  root.children = {"seq_combat", "seq_fallback"};
  panel.nodes.push_back(root);
  TreeNode combat;
  combat.node_id = "seq_combat";
  combat.type = NodeType::Sequence;
  combat.children = {"cond_has_target", "dec_cooldown"};
  panel.nodes.push_back(combat);
  TreeNode fallback;
  fallback.node_id = "seq_fallback";
  fallback.type = NodeType::Sequence;
  fallback.children = {"act_move_home", "act_patrol"};
  panel.nodes.push_back(fallback);
  return panel;
}

namespace detail {
inline bool valid_id(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength) return false;
  if (id[0] < 'a' || id[0] > 'z') return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '_';
    if (!ok) return false;
  }
  return true;
}
inline bool is_composite(NodeType type) {
  return type == NodeType::Selector ||
         type == NodeType::Sequence;
}
}  // namespace detail

inline std::string validate_node_shape(const TreeNode& node) {
  if (!detail::valid_id(node.node_id))
    return "BehaviorTreeNodeIdInvalid";
  const std::string where = "node_id=" + node.node_id;
  // Child-count constraints per node type.
  if (detail::is_composite(node.type) &&
      (node.children.size() < 2 ||
       node.children.size() > kMaxChildren))
    return "BehaviorTreeChildCountInvalid:" + where +
           ":type=" + node_type_name(node.type) +
           ":children=" + std::to_string(node.children.size()) +
           ":range=2.." + std::to_string(kMaxChildren);
  if (node.type == NodeType::Decorator &&
      node.children.size() != 1)
    return "BehaviorTreeChildCountInvalid:" + where +
           ":type=decorator:children=" +
           std::to_string(node.children.size()) + ":expected=1";
  if (node.type == NodeType::Leaf && !node.children.empty())
    return "BehaviorTreeChildCountInvalid:" + where +
           ":type=leaf:children=" +
           std::to_string(node.children.size()) + ":expected=0";
  for (std::size_t i = 0; i < node.children.size(); ++i) {
    if (!detail::valid_id(node.children[i]))
      return "BehaviorTreeChildIdInvalid:" + where +
             ":index=" + std::to_string(i);
    if (node.children[i] == node.node_id)
      return "BehaviorTreeSelfChildRefused:" + where;
    for (std::size_t j = 0; j < i; ++j)
      if (node.children[j] == node.children[i])
        return "BehaviorTreeDuplicateChild:" + where +
               ":child_id=" + node.children[i];
  }
  // Decorator kind and parameters.
  if (node.type == NodeType::Decorator &&
      node.decorator_kind == DecoratorKind::None)
    return "BehaviorTreeDecoratorKindMissing:" + where;
  if (node.type != NodeType::Decorator &&
      node.decorator_kind != DecoratorKind::None)
    return "BehaviorTreeDecoratorKindOnNonDecorator:" + where +
           ":type=" + node_type_name(node.type) +
           ":decorator_kind=" +
           decorator_kind_name(node.decorator_kind);
  const bool params_zero = node.repeat_count == 0 &&
                           node.cooldown_ms == 0 &&
                           node.timeout_ms == 0;
  switch (node.decorator_kind) {
    case DecoratorKind::Repeater:
      if (node.repeat_count < 1 ||
          node.repeat_count > kMaxRepeatCount ||
          node.cooldown_ms != 0 || node.timeout_ms != 0)
        return "BehaviorTreeDecoratorParamsInvalid:" + where +
               ":decorator_kind=repeater:repeat_count=" +
               std::to_string(node.repeat_count) + ":range=1.." +
               std::to_string(kMaxRepeatCount);
      break;
    case DecoratorKind::Cooldown:
      if (node.cooldown_ms < 1 ||
          node.cooldown_ms > kMaxCooldownMs ||
          node.repeat_count != 0 || node.timeout_ms != 0)
        return "BehaviorTreeDecoratorParamsInvalid:" + where +
               ":decorator_kind=cooldown:cooldown_ms=" +
               std::to_string(node.cooldown_ms) + ":range=1.." +
               std::to_string(kMaxCooldownMs);
      break;
    case DecoratorKind::Timeout:
      if (node.timeout_ms < 1 ||
          node.timeout_ms > kMaxTimeoutMs ||
          node.repeat_count != 0 || node.cooldown_ms != 0)
        return "BehaviorTreeDecoratorParamsInvalid:" + where +
               ":decorator_kind=timeout:timeout_ms=" +
               std::to_string(node.timeout_ms) + ":range=1.." +
               std::to_string(kMaxTimeoutMs);
      break;
    default:
      if (!params_zero)
        return "BehaviorTreeDecoratorParamsInvalid:" + where +
               ":decorator_kind=" +
               decorator_kind_name(node.decorator_kind) +
               ":expected_params=0";
      break;
  }
  // Leaf kind and reference.
  if (node.type == NodeType::Leaf &&
      node.leaf_kind == LeafKind::None)
    return "BehaviorTreeLeafKindMissing:" + where;
  if (node.type != NodeType::Leaf &&
      node.leaf_kind != LeafKind::None)
    return "BehaviorTreeLeafKindOnNonLeaf:" + where +
           ":type=" + node_type_name(node.type) +
           ":leaf_kind=" + leaf_kind_name(node.leaf_kind);
  if (node.type == NodeType::Leaf &&
      !detail::valid_id(node.leaf_ref))
    return "BehaviorTreeLeafRefInvalid:" + where +
           ":leaf_kind=" + leaf_kind_name(node.leaf_kind);
  if (node.type != NodeType::Leaf && !node.leaf_ref.empty())
    return "BehaviorTreeLeafRefOnNonLeaf:" + where +
           ":type=" + node_type_name(node.type);
  // Blackboard reference shape; existence, type and
  // write access are checked against the panel.
  if (node.blackboard_key.empty()) {
    if (node.blackboard_type != BlackboardType::None ||
        node.blackboard_access != BlackboardAccess::None)
      return "BehaviorTreeBlackboardRefIncomplete:" + where +
             ":blackboard_key=empty";
  } else {
    if (!detail::valid_id(node.blackboard_key))
      return "BehaviorTreeBlackboardKeyInvalid:" + where;
    if (node.blackboard_type == BlackboardType::None ||
        node.blackboard_access == BlackboardAccess::None)
      return "BehaviorTreeBlackboardRefIncomplete:" + where +
             ":blackboard_key=" + node.blackboard_key;
    if (node.type != NodeType::Leaf)
      return "BehaviorTreeBlackboardRefOnNonLeaf:" + where +
             ":type=" + node_type_name(node.type) +
             ":blackboard_key=" + node.blackboard_key;
  }
  if (node.type == NodeType::Leaf &&
      node.leaf_kind == LeafKind::Condition &&
      node.blackboard_key.empty())
    return "BehaviorTreeConditionWithoutBlackboardKey:" + where;
  if (node.type == NodeType::Leaf &&
      node.leaf_kind == LeafKind::Condition &&
      node.blackboard_access != BlackboardAccess::Read)
    return "BehaviorTreeConditionAccessNotRead:" + where +
           ":blackboard_access=" +
           blackboard_access_name(node.blackboard_access);
  return "";
}

inline std::string validate_blackboard(
    const BehaviorTreePanel& panel) {
  if (panel.blackboard.size() > kMaxBlackboardKeys)
    return "BehaviorTreeBlackboardCountOverLimit:count=" +
           std::to_string(panel.blackboard.size()) +
           ":max=" + std::to_string(kMaxBlackboardKeys);
  for (std::size_t i = 0; i < panel.blackboard.size(); ++i) {
    const BlackboardEntry& entry = panel.blackboard[i];
    if (!detail::valid_id(entry.key))
      return "BehaviorTreeBlackboardKeyInvalid:index=" +
             std::to_string(i);
    if (entry.type == BlackboardType::None)
      return "BehaviorTreeBlackboardTypeMissing:key=" + entry.key;
    if (i > 0 && panel.blackboard[i - 1].key >= entry.key)
      return "BehaviorTreeBlackboardNotSortedUnique:key=" +
             entry.key;
  }
  return "";
}

namespace detail {
// Iterative cycle check over child edges. Returns
// the node id where a cycle closes, or "".
inline std::string find_cycle(const BehaviorTreePanel& panel) {
  // 0 = unseen, 1 = on stack, 2 = done.
  std::vector<int> state(panel.nodes.size(), 0);
  const auto index_of = [&panel](const std::string& id) {
    for (std::size_t i = 0; i < panel.nodes.size(); ++i)
      if (panel.nodes[i].node_id == id)
        return static_cast<std::ptrdiff_t>(i);
    return static_cast<std::ptrdiff_t>(-1);
  };
  for (std::size_t start = 0; start < panel.nodes.size();
       ++start) {
    if (state[start] != 0) continue;
    std::vector<std::pair<std::size_t, std::size_t>> stack;
    stack.push_back({start, 0});
    state[start] = 1;
    while (!stack.empty()) {
      const std::size_t at = stack.back().first;
      std::size_t& child_at = stack.back().second;
      const TreeNode& node = panel.nodes[at];
      if (child_at >= node.children.size()) {
        state[at] = 2;
        stack.pop_back();
        continue;
      }
      const std::string child_id = node.children[child_at++];
      const std::ptrdiff_t child = index_of(child_id);
      if (child < 0) continue;
      const std::size_t child_index =
          static_cast<std::size_t>(child);
      if (state[child_index] == 1) return child_id;
      if (state[child_index] == 0) {
        state[child_index] = 1;
        stack.push_back({child_index, 0});
      }
    }
  }
  return "";
}
// Nodes reachable from the root, in preorder.
// Caller guarantees the graph is acyclic and every
// child exists.
inline std::vector<std::string> preorder_from_root(
    const BehaviorTreePanel& panel) {
  std::vector<std::string> order;
  if (panel.find_node(panel.root_id) == nullptr) return order;
  std::vector<std::string> stack;
  stack.push_back(panel.root_id);
  while (!stack.empty()) {
    const std::string id = stack.back();
    stack.pop_back();
    order.push_back(id);
    const TreeNode* node = panel.find_node(id);
    for (std::size_t i = node->children.size(); i-- > 0;)
      stack.push_back(node->children[i]);
  }
  return order;
}
inline std::size_t depth_from(const BehaviorTreePanel& panel,
                              const std::string& node_id) {
  const TreeNode* node = panel.find_node(node_id);
  if (node == nullptr || node->children.empty()) return 1;
  std::size_t deepest = 0;
  for (const std::string& child : node->children) {
    const std::size_t child_depth = depth_from(panel, child);
    if (child_depth > deepest) deepest = child_depth;
  }
  return deepest + 1;
}
}  // namespace detail

// Graph shape: everything except whole-tree
// completeness. Draft edits validate against this,
// so nodes may exist before they are attached.
inline std::string validate_graph_shape(
    const BehaviorTreePanel& panel) {
  if (panel.executed)
    return "BehaviorTreeExecutedInDataLayer:executed=true"
           ":expected=false";
  if (!detail::valid_id(panel.tree_id))
    return "BehaviorTreeIdInvalid";
  if (panel.nodes.size() > kMaxNodes)
    return "BehaviorTreeNodeCountOverLimit:count=" +
           std::to_string(panel.nodes.size()) +
           ":max=" + std::to_string(kMaxNodes);
  std::string err = validate_blackboard(panel);
  if (!err.empty()) return err;
  for (std::size_t i = 0; i < panel.nodes.size(); ++i) {
    err = validate_node_shape(panel.nodes[i]);
    if (!err.empty()) return err;
    if (i > 0 && panel.nodes[i - 1].node_id >=
                     panel.nodes[i].node_id)
      return "BehaviorTreeNodesNotSortedUnique:node_id=" +
             panel.nodes[i].node_id;
  }
  if (!panel.root_id.empty()) {
    const TreeNode* root = panel.find_node(panel.root_id);
    if (root == nullptr)
      return "BehaviorTreeRootNotFound:root_id=" + panel.root_id;
    if (root->type == NodeType::Leaf)
      return "BehaviorTreeRootIsLeaf:root_id=" + panel.root_id;
  }
  // Child existence, single parenthood and
  // blackboard reference checks.
  for (const TreeNode& node : panel.nodes) {
    for (const std::string& child_id : node.children)
      if (panel.find_node(child_id) == nullptr)
        return "BehaviorTreeChildNotFound:node_id=" +
               node.node_id + ":child_id=" + child_id;
    if (!node.blackboard_key.empty()) {
      const BlackboardEntry* entry =
          panel.find_key(node.blackboard_key);
      if (entry == nullptr)
        return "BehaviorTreeBlackboardKeyNotFound:node_id=" +
               node.node_id +
               ":blackboard_key=" + node.blackboard_key;
      if (entry->type != node.blackboard_type)
        return "BehaviorTreeBlackboardTypeMismatch:node_id=" +
               node.node_id +
               ":blackboard_key=" + node.blackboard_key +
               ":node_type=" +
               blackboard_type_name(node.blackboard_type) +
               ":key_type=" + blackboard_type_name(entry->type);
      const bool writes =
          node.blackboard_access == BlackboardAccess::Write ||
          node.blackboard_access == BlackboardAccess::ReadWrite;
      if (writes && !entry->writable)
        return "BehaviorTreeBlackboardWriteRefused:node_id=" +
               node.node_id +
               ":blackboard_key=" + node.blackboard_key +
               ":writable=false";
    }
  }
  for (const TreeNode& node : panel.nodes) {
    std::size_t parents = 0;
    for (const TreeNode& other : panel.nodes)
      for (const std::string& child_id : other.children)
        if (child_id == node.node_id) ++parents;
    if (parents > 1)
      return "BehaviorTreeSharedChildRefused:node_id=" +
             node.node_id +
             ":parents=" + std::to_string(parents);
  }
  const std::string cycle = detail::find_cycle(panel);
  if (!cycle.empty())
    return "BehaviorTreeCycleRefused:node_id=" + cycle;
  return "";
}

// Strict whole-tree check: shape plus a root that
// reaches every node within the depth cap.
inline std::string validate_panel(
    const BehaviorTreePanel& panel) {
  const std::string err = validate_graph_shape(panel);
  if (!err.empty()) return err;
  if (panel.nodes.empty())
    return "BehaviorTreeEmpty:count=0";
  if (panel.root_id.empty())
    return "BehaviorTreeRootMissing:nodes=" +
           std::to_string(panel.nodes.size());
  const std::vector<std::string> order =
      detail::preorder_from_root(panel);
  if (order.size() != panel.nodes.size()) {
    for (const TreeNode& node : panel.nodes) {
      bool reached = false;
      for (const std::string& id : order)
        if (id == node.node_id) reached = true;
      if (!reached)
        return "BehaviorTreeNodeUnreachable:node_id=" +
               node.node_id + ":root_id=" + panel.root_id;
    }
  }
  const std::size_t depth =
      detail::depth_from(panel, panel.root_id);
  if (depth > kMaxDepth)
    return "BehaviorTreeDepthOverLimit:depth=" +
           std::to_string(depth) +
           ":max=" + std::to_string(kMaxDepth);
  return "";
}

// Transactional edits: validate the would-be graph
// shape first; on refusal the panel is left
// untouched. Draft states (unreachable nodes) are
// allowed between edits; cycles never are.
inline std::string add_node(BehaviorTreePanel* panel,
                            const TreeNode& node) {
  if (panel->find_node(node.node_id) != nullptr)
    return "BehaviorTreeNodeIdDuplicate:node_id=" + node.node_id;
  BehaviorTreePanel next = *panel;
  std::size_t at = 0;
  while (at < next.nodes.size() &&
         next.nodes[at].node_id < node.node_id)
    ++at;
  next.nodes.insert(next.nodes.begin() +
                        static_cast<std::ptrdiff_t>(at),
                    node);
  const std::string err = validate_graph_shape(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_node(BehaviorTreePanel* panel,
                               const std::string& node_id) {
  if (panel->find_node(node_id) == nullptr)
    return "BehaviorTreeNodeNotFound:node_id=" + node_id;
  if (panel->root_id == node_id)
    return "BehaviorTreeRemoveRootRefused:node_id=" + node_id;
  for (const TreeNode& node : panel->nodes)
    for (const std::string& child_id : node.children)
      if (child_id == node_id)
        return "BehaviorTreeRemoveReferencedRefused:node_id=" +
               node_id + ":parent_id=" + node.node_id;
  BehaviorTreePanel next = *panel;
  std::vector<TreeNode> kept;
  for (const TreeNode& node : next.nodes)
    if (node.node_id != node_id) kept.push_back(node);
  next.nodes = kept;
  const std::string err = validate_graph_shape(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_node_children(
    BehaviorTreePanel* panel, const std::string& node_id,
    const std::vector<std::string>& children) {
  if (panel->find_node(node_id) == nullptr)
    return "BehaviorTreeNodeNotFound:node_id=" + node_id;
  BehaviorTreePanel next = *panel;
  for (TreeNode& node : next.nodes)
    if (node.node_id == node_id) node.children = children;
  const std::string err = validate_graph_shape(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_root(BehaviorTreePanel* panel,
                            const std::string& root_id) {
  BehaviorTreePanel next = *panel;
  next.root_id = root_id;
  const std::string err = validate_graph_shape(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_blackboard_key(
    BehaviorTreePanel* panel, const BlackboardEntry& entry) {
  if (panel->find_key(entry.key) != nullptr)
    return "BehaviorTreeBlackboardKeyDuplicate:key=" + entry.key;
  BehaviorTreePanel next = *panel;
  std::size_t at = 0;
  while (at < next.blackboard.size() &&
         next.blackboard[at].key < entry.key)
    ++at;
  next.blackboard.insert(next.blackboard.begin() +
                             static_cast<std::ptrdiff_t>(at),
                         entry);
  const std::string err = validate_graph_shape(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_blackboard_key(
    BehaviorTreePanel* panel, const std::string& key) {
  if (panel->find_key(key) == nullptr)
    return "BehaviorTreeBlackboardKeyNotFound:key=" + key;
  for (const TreeNode& node : panel->nodes)
    if (node.blackboard_key == key)
      return "BehaviorTreeRemoveReferencedKeyRefused:key=" + key +
             ":node_id=" + node.node_id;
  BehaviorTreePanel next = *panel;
  std::vector<BlackboardEntry> kept;
  for (const BlackboardEntry& entry : next.blackboard)
    if (entry.key != key) kept.push_back(entry);
  next.blackboard = kept;
  const std::string err = validate_graph_shape(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

struct BehaviorTreeReport {
  std::string error;
  std::string tree_id;
  std::string root_id;
  std::size_t node_count = 0;
  std::size_t selector_count = 0;
  std::size_t sequence_count = 0;
  std::size_t decorator_count = 0;
  std::size_t leaf_count = 0;
  std::size_t blackboard_key_count = 0;
  std::size_t max_depth = 0;
  std::vector<std::string> preorder;
  // Report only: nothing is executed.
  bool executed = false;
  bool ok() const { return error.empty(); }
};

inline BehaviorTreeReport report_panel(
    const BehaviorTreePanel& panel) {
  BehaviorTreeReport report;
  report.error = validate_panel(panel);
  if (!report.error.empty()) return report;
  report.tree_id = panel.tree_id;
  report.root_id = panel.root_id;
  report.node_count = panel.nodes.size();
  for (const TreeNode& node : panel.nodes) {
    switch (node.type) {
      case NodeType::Selector: ++report.selector_count; break;
      case NodeType::Sequence: ++report.sequence_count; break;
      case NodeType::Decorator: ++report.decorator_count; break;
      case NodeType::Leaf: ++report.leaf_count; break;
    }
  }
  report.blackboard_key_count = panel.blackboard.size();
  report.max_depth = detail::depth_from(panel, panel.root_id);
  report.preorder = detail::preorder_from_root(panel);
  return report;
}

// Executing or ticking is outside the data layer.
// The strict tree check runs first so a broken
// tree is refused for its own named reason; a
// valid tree is still not executed here,
// executed=false either way.
inline std::string execute_tree(const BehaviorTreePanel& panel) {
  const std::string err = validate_panel(panel);
  if (!err.empty()) return err;
  return "BehaviorTreeExecuteRefused:tree_id=" + panel.tree_id +
         ":root_id=" + panel.root_id +
         ":executed=false:real_execution=NOT_VERIFIED";
}
inline std::string tick_node(const BehaviorTreePanel& panel,
                             const std::string& node_id) {
  if (panel.find_node(node_id) == nullptr)
    return "BehaviorTreeNodeNotFound:node_id=" + node_id;
  return "BehaviorTreeTickRefused:tree_id=" + panel.tree_id +
         ":node_id=" + node_id +
         ":executed=false:real_execution=NOT_VERIFIED";
}

inline std::string describe_panel(
    const BehaviorTreePanel& panel) {
  const BehaviorTreeReport report = report_panel(panel);
  return "BehaviorTreePanel tree_id=" + panel.tree_id +
         " root_id=" + panel.root_id +
         " nodes=" + std::to_string(report.node_count) +
         " selectors=" + std::to_string(report.selector_count) +
         " sequences=" + std::to_string(report.sequence_count) +
         " decorators=" + std::to_string(report.decorator_count) +
         " leaves=" + std::to_string(report.leaf_count) +
         " blackboard_keys=" +
         std::to_string(report.blackboard_key_count) +
         " max_depth=" + std::to_string(report.max_depth) +
         " executed=false"
         " real_window=NOT_VERIFIED"
         " real_execution=NOT_VERIFIED";
}

// ---- Deterministic serialization -------------------
// Line format, fields in fixed order, children in
// authored order. Same panel always serializes to
// the same bytes; deserialize is strict about
// structure and transactional on the target panel,
// and only a strictly valid whole tree serializes
// at all: a draft with unreachable nodes is
// refused by name instead of being written out.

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
inline bool unescape(const std::string& value, std::string* out) {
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
inline std::vector<std::string> split_csv(const std::string& text) {
  std::vector<std::string> parts;
  if (text == "~") return parts;
  std::size_t start = 0;
  while (start <= text.size()) {
    const std::size_t end = text.find(',', start);
    if (end == std::string::npos) {
      parts.push_back(text.substr(start));
      break;
    }
    parts.push_back(text.substr(start, end - start));
    start = end + 1;
  }
  return parts;
}
inline std::string join_csv(const std::vector<std::string>& parts) {
  if (parts.empty()) return "~";
  std::string out;
  for (std::size_t i = 0; i < parts.size(); ++i) {
    if (i > 0) out += ",";
    out += escape(parts[i]);
  }
  return out;
}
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
  if (!parse_u64(text.substr(negative ? 1 : 0), &magnitude) ||
      magnitude > 0x7fffffffffffffffull)
    return false;
  *value = negative ? -static_cast<std::int64_t>(magnitude)
                    : static_cast<std::int64_t>(magnitude);
  return true;
}
inline bool parse_bool(const std::string& text, bool* value) {
  if (text == "0") { *value = false; return true; }
  if (text == "1") { *value = true; return true; }
  return false;
}
inline const char* bool_text(bool value) {
  return value ? "1" : "0";
}
inline bool node_type_from(const std::string& name,
                           NodeType* out) {
  if (name == "selector") *out = NodeType::Selector;
  else if (name == "sequence") *out = NodeType::Sequence;
  else if (name == "decorator") *out = NodeType::Decorator;
  else if (name == "leaf") *out = NodeType::Leaf;
  else return false;
  return true;
}
inline bool decorator_kind_from(const std::string& name,
                                DecoratorKind* out) {
  if (name == "none") *out = DecoratorKind::None;
  else if (name == "inverter") *out = DecoratorKind::Inverter;
  else if (name == "repeater") *out = DecoratorKind::Repeater;
  else if (name == "cooldown") *out = DecoratorKind::Cooldown;
  else if (name == "timeout") *out = DecoratorKind::Timeout;
  else if (name == "force_success")
    *out = DecoratorKind::ForceSuccess;
  else if (name == "force_failure")
    *out = DecoratorKind::ForceFailure;
  else return false;
  return true;
}
inline bool leaf_kind_from(const std::string& name,
                           LeafKind* out) {
  if (name == "none") *out = LeafKind::None;
  else if (name == "action") *out = LeafKind::Action;
  else if (name == "condition") *out = LeafKind::Condition;
  else return false;
  return true;
}
inline bool blackboard_type_from(const std::string& name,
                                 BlackboardType* out) {
  if (name == "none") *out = BlackboardType::None;
  else if (name == "bool") *out = BlackboardType::Bool;
  else if (name == "int") *out = BlackboardType::Int;
  else if (name == "float") *out = BlackboardType::Float;
  else if (name == "string") *out = BlackboardType::String;
  else if (name == "vec3") *out = BlackboardType::Vec3;
  else if (name == "entity") *out = BlackboardType::Entity;
  else return false;
  return true;
}
inline bool blackboard_access_from(const std::string& name,
                                   BlackboardAccess* out) {
  if (name == "none") *out = BlackboardAccess::None;
  else if (name == "read") *out = BlackboardAccess::Read;
  else if (name == "write") *out = BlackboardAccess::Write;
  else if (name == "read_write")
    *out = BlackboardAccess::ReadWrite;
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

inline SerializeResult serialize_panel(
    const BehaviorTreePanel& panel) {
  SerializeResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  std::string& out = result.text;
  out += "behaviortree72-panel v1\n";
  out += "executed=false\n";
  out += "tree tree_id=" + detail::escape(panel.tree_id) +
         " root_id=" + detail::escape(panel.root_id) + "\n";
  out += "blackboard count=" +
         std::to_string(panel.blackboard.size()) + "\n";
  for (const BlackboardEntry& entry : panel.blackboard)
    out += "key key=" + detail::escape(entry.key) +
           " type=" + blackboard_type_name(entry.type) +
           " writable=" + detail::bool_text(entry.writable) +
           "\n";
  out += "nodes count=" + std::to_string(panel.nodes.size()) +
         "\n";
  for (const TreeNode& node : panel.nodes)
    out += "node node_id=" + detail::escape(node.node_id) +
           " type=" + node_type_name(node.type) +
           " decorator_kind=" +
           decorator_kind_name(node.decorator_kind) +
           " leaf_kind=" + leaf_kind_name(node.leaf_kind) +
           " leaf_ref=" + detail::escape(node.leaf_ref) +
           " children=" + detail::join_csv(node.children) +
           " repeat_count=" + std::to_string(node.repeat_count) +
           " cooldown_ms=" + std::to_string(node.cooldown_ms) +
           " timeout_ms=" + std::to_string(node.timeout_ms) +
           " blackboard_key=" +
           detail::escape(node.blackboard_key) +
           " blackboard_type=" +
           blackboard_type_name(node.blackboard_type) +
           " blackboard_access=" +
           blackboard_access_name(node.blackboard_access) + "\n";
  return result;
}

// Strict, transactional parse: on any refusal the
// target panel is left untouched.
inline std::string deserialize_panel(const std::string& text,
                                     BehaviorTreePanel* panel) {
  const std::vector<std::string> lines = detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string("BehaviorTreeDeserializeInvalid:line=") +
           std::to_string(cursor + 1) + ":reason=" + reason;
  };
  const auto next_fields =
      [&lines, &cursor](const char* tag, std::size_t field_count,
                        std::vector<std::string>* fields) {
        if (cursor >= lines.size()) return false;
        *fields = detail::split_fields(lines[cursor]);
        if (fields->size() != field_count + 1 ||
            (*fields)[0] != tag)
          return false;
        ++cursor;
        return true;
      };
  if (lines.size() < 2 || lines[0] != "behaviortree72-panel v1")
    return "BehaviorTreeDeserializeInvalid:line=1:reason=header";
  if (lines[1] != "executed=false")
    return "BehaviorTreeDeserializeInvalid:line=2:reason="
           "executed_not_false";
  cursor = 2;
  BehaviorTreePanel next;
  next.nodes.clear();
  next.blackboard.clear();
  std::vector<std::string> fields;
  std::string value;
  std::int64_t i64 = 0;
  std::uint64_t u64 = 0;
  const auto text_field = [&fields, &value](std::size_t index,
                                            const char* key,
                                            std::string* out) {
    return detail::field_value(fields, index, key, &value) &&
           detail::unescape(value, out);
  };
  const auto int_field = [&fields, &value, &i64](
                             std::size_t index, const char* key,
                             int* out) {
    if (!detail::field_value(fields, index, key, &value) ||
        !detail::parse_i64(value, &i64) || i64 < -2147483648ll ||
        i64 > 2147483647ll)
      return false;
    *out = static_cast<int>(i64);
    return true;
  };
  const auto count_field = [&fields, &value, &u64](
                               std::size_t* out) {
    if (!detail::field_value(fields, 1, "count", &value) ||
        !detail::parse_u64(value, &u64) || u64 > 100000)
      return false;
    *out = static_cast<std::size_t>(u64);
    return true;
  };
  if (!next_fields("tree", 2, &fields) ||
      !text_field(1, "tree_id", &next.tree_id) ||
      !text_field(2, "root_id", &next.root_id))
    return fail("tree_line");
  std::size_t key_count = 0;
  if (!next_fields("blackboard", 1, &fields) ||
      !count_field(&key_count))
    return fail("blackboard_line");
  for (std::size_t i = 0; i < key_count; ++i) {
    BlackboardEntry entry;
    if (!next_fields("key", 3, &fields) ||
        !text_field(1, "key", &entry.key) ||
        !detail::field_value(fields, 2, "type", &value) ||
        !detail::blackboard_type_from(value, &entry.type) ||
        !detail::field_value(fields, 3, "writable", &value) ||
        !detail::parse_bool(value, &entry.writable))
      return fail("key_line");
    next.blackboard.push_back(entry);
  }
  std::size_t node_count = 0;
  if (!next_fields("nodes", 1, &fields) ||
      !count_field(&node_count))
    return fail("nodes_line");
  for (std::size_t i = 0; i < node_count; ++i) {
    TreeNode node;
    std::string children_text;
    if (!next_fields("node", 12, &fields) ||
        !text_field(1, "node_id", &node.node_id) ||
        !detail::field_value(fields, 2, "type", &value) ||
        !detail::node_type_from(value, &node.type) ||
        !detail::field_value(fields, 3, "decorator_kind",
                             &value) ||
        !detail::decorator_kind_from(value,
                                     &node.decorator_kind) ||
        !detail::field_value(fields, 4, "leaf_kind", &value) ||
        !detail::leaf_kind_from(value, &node.leaf_kind) ||
        !text_field(5, "leaf_ref", &node.leaf_ref) ||
        !detail::field_value(fields, 6, "children",
                             &children_text) ||
        !int_field(7, "repeat_count", &node.repeat_count) ||
        !int_field(8, "cooldown_ms", &node.cooldown_ms) ||
        !int_field(9, "timeout_ms", &node.timeout_ms) ||
        !text_field(10, "blackboard_key", &node.blackboard_key) ||
        !detail::field_value(fields, 11, "blackboard_type",
                             &value) ||
        !detail::blackboard_type_from(value,
                                      &node.blackboard_type) ||
        !detail::field_value(fields, 12, "blackboard_access",
                             &value) ||
        !detail::blackboard_access_from(
            value, &node.blackboard_access))
      return fail("node_line");
    for (const std::string& part :
         detail::split_csv(children_text)) {
      std::string child;
      if (!detail::unescape(part, &child)) return fail("node_line");
      node.children.push_back(child);
    }
    next.nodes.push_back(node);
  }
  if (cursor != lines.size()) return fail("trailing_lines");
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

}  // namespace wf::editor::behaviortree72
