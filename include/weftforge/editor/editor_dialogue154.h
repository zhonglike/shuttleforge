#pragma once

// Shuttleforge editor, 154th cut B group
// (2026-12-27): dialogue tree upgrade, mounted as
// a section of the existing Quest / Dialogue
// panel (panels79 draw_quest over quest64, below
// the quest153 section), not a new panel: registry
// stays 68, the editor i18n table stays 114
// entries and the CJK atlas merge stays 359
// (English section copy, ripple zero asserted in
// tests). editor_app.cpp unchanged.
//
// What this adds over quest64 (dialogue trees with
// nodes, choices, always / quest-completed /
// has-item / flag-set conditions and jumps,
// unreachable nodes reported) and quest153 (quest
// chains, not dialogue):
//   - dialogue trees with id / title / start node;
//     nodes with id / speaker / text, an optional
//     fallthrough jump (next_node_id) and an
//     authored terminal flag; choice branches with
//     id / text / jump target and a named
//     condition: always, flag set, flag clear,
//     numeric comparison (equal / not-equal /
//     less / less-equal / greater / greater-equal
//     against an authored threshold),
//     quest-completed and has-item;
//   - an authored variable snapshot (flag and
//     numeric entries) that conditions read.
//     Branch availability (available / unavailable /
//     withheld by name) is a pure function of the
//     authored tree plus that snapshot; quest and
//     item conditions read snapshot entries too, so
//     no quest, inventory or world state is ever
//     contacted. Reachability from the start node
//     and trapped cycles are pure graph functions;
//   - diagnostics, not structural invalidity
//     (quest153 paradigm), 20 kinds: duplicate
//     tree / node / choice / variable id, empty
//     tree, missing start node, dangling jump
//     (choice target or fallthrough), trapped
//     cycle (a jump cycle with no exit edge and no
//     terminal node; a hub cycle with an exit is
//     legitimate and never diagnosed), unreachable
//     node, empty tree title / speaker / node text
//     / choice text, dead-end node, terminal node
//     with branches, duplicate branch (same target
//     and condition twice on one node), missing
//     condition reference, invalid condition shape,
//     missing condition variable (absent or wrong
//     snapshot kind) and capacity exceeded. Each
//     is named and can be healed one at a time,
//     strictly reducing the count, until summary
//     ok; placeholder heals are disclosed;
//   - every edit transactional: the candidate is
//     validated whole and refused by name if it
//     would create a diagnostic that was not there
//     before; a refusal leaves the state
//     byte-identical (serialize154). Pre-existing
//     diagnostics never block unrelated edits or
//     heals; renaming a node id rewrites the start
//     node, fallthrough jumps and choice targets
//     in the same transaction, and renaming a
//     variable rewrites condition references;
//   - strict serialization round-trip exact
//     (diagnostic states round-trip as
//     diagnostics); malformed header / settings /
//     count / shape / enum / number / range /
//     escape / missing-end / trailing text is
//     refused by name.
//
// Honest limits: dialogue runtime execution
// NOT_DONE (nothing here plays a conversation,
// walks a branch at runtime or touches a game
// world; availability and reachability are static
// authored-data evaluations), persistence NOT_DONE
// (serialize154 is canonical in-memory text, not a
// saved format), real window / real click / GPU
// NOT_VERIFIED. A3 unauthorized, no AiPolicy
// widened, no claim of surpassing UE.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"

namespace wf::editor::dialogue154 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInQuestPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kDialogueRuntimeDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredDialogueOnly = true;
inline constexpr std::size_t kAppPanelCount154 = 68;
inline constexpr std::size_t kI18nEntryCount154 = 114;
inline constexpr std::size_t kCjkMergeCount154 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxTrees154 = 128;
inline constexpr std::size_t kMaxNodesPerTree154 = 256;
inline constexpr std::size_t kMaxChoicesPerNode154 = 16;
inline constexpr std::size_t kMaxVariables154 = 128;
inline constexpr std::size_t kMaxIdLength154 = 64;
inline constexpr std::size_t kMaxTitleLength154 = 128;
inline constexpr std::size_t kMaxSpeakerLength154 = 64;
inline constexpr std::size_t kMaxTextLength154 = 512;
inline constexpr std::size_t kMaxChoiceTextLength154 = 256;
inline constexpr std::int64_t kMaxThreshold154 =
    1000000000LL;

enum class ConditionKind154 {
  Always,
  FlagSet,
  FlagClear,
  Numeric,
  QuestCompleted,
  HasItem,
};

inline const char* condition_kind_name154(
    ConditionKind154 kind) {
  switch (kind) {
    case ConditionKind154::Always: return "always";
    case ConditionKind154::FlagSet: return "flag_set";
    case ConditionKind154::FlagClear: return "flag_clear";
    case ConditionKind154::Numeric: return "numeric";
    case ConditionKind154::QuestCompleted:
      return "quest_completed";
    case ConditionKind154::HasItem: return "has_item";
  }
  return "always";
}

enum class Comparator154 {
  Equal,
  NotEqual,
  Less,
  LessEqual,
  Greater,
  GreaterEqual,
};

inline const char* comparator_name154(
    Comparator154 comparator) {
  switch (comparator) {
    case Comparator154::Equal: return "eq";
    case Comparator154::NotEqual: return "ne";
    case Comparator154::Less: return "lt";
    case Comparator154::LessEqual: return "le";
    case Comparator154::Greater: return "gt";
    case Comparator154::GreaterEqual: return "ge";
  }
  return "eq";
}

inline bool compare154(Comparator154 comparator,
                       std::int64_t value,
                       std::int64_t threshold) {
  switch (comparator) {
    case Comparator154::Equal: return value == threshold;
    case Comparator154::NotEqual: return value != threshold;
    case Comparator154::Less: return value < threshold;
    case Comparator154::LessEqual: return value <= threshold;
    case Comparator154::Greater: return value > threshold;
    case Comparator154::GreaterEqual:
      return value >= threshold;
  }
  return false;
}

enum class VariableKind154 { Flag, Numeric };

inline const char* variable_kind_name154(
    VariableKind154 kind) {
  switch (kind) {
    case VariableKind154::Flag: return "flag";
    case VariableKind154::Numeric: return "numeric";
  }
  return "flag";
}

enum class DiagnosticKind154 {
  DuplicateTreeId,
  DuplicateNodeId,
  DuplicateChoiceId,
  DuplicateVariableId,
  EmptyTree,
  MissingStartNode,
  DanglingJump,
  TrappedCycle,
  UnreachableNode,
  EmptyTreeTitle,
  EmptySpeaker,
  EmptyNodeText,
  EmptyChoiceText,
  DeadEndNode,
  TerminalWithBranches,
  DuplicateBranch,
  MissingConditionRef,
  InvalidCondition,
  MissingConditionVariable,
  CapacityExceeded,
};

inline const char* diagnostic_kind_name154(
    DiagnosticKind154 kind) {
  switch (kind) {
    case DiagnosticKind154::DuplicateTreeId:
      return "DuplicateTreeId";
    case DiagnosticKind154::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind154::DuplicateChoiceId:
      return "DuplicateChoiceId";
    case DiagnosticKind154::DuplicateVariableId:
      return "DuplicateVariableId";
    case DiagnosticKind154::EmptyTree: return "EmptyTree";
    case DiagnosticKind154::MissingStartNode:
      return "MissingStartNode";
    case DiagnosticKind154::DanglingJump:
      return "DanglingJump";
    case DiagnosticKind154::TrappedCycle:
      return "TrappedCycle";
    case DiagnosticKind154::UnreachableNode:
      return "UnreachableNode";
    case DiagnosticKind154::EmptyTreeTitle:
      return "EmptyTreeTitle";
    case DiagnosticKind154::EmptySpeaker:
      return "EmptySpeaker";
    case DiagnosticKind154::EmptyNodeText:
      return "EmptyNodeText";
    case DiagnosticKind154::EmptyChoiceText:
      return "EmptyChoiceText";
    case DiagnosticKind154::DeadEndNode:
      return "DeadEndNode";
    case DiagnosticKind154::TerminalWithBranches:
      return "TerminalWithBranches";
    case DiagnosticKind154::DuplicateBranch:
      return "DuplicateBranch";
    case DiagnosticKind154::MissingConditionRef:
      return "MissingConditionRef";
    case DiagnosticKind154::InvalidCondition:
      return "InvalidCondition";
    case DiagnosticKind154::MissingConditionVariable:
      return "MissingConditionVariable";
    case DiagnosticKind154::CapacityExceeded:
      return "CapacityExceeded";
  }
  return "UnknownDiagnostic";
}

namespace detail {
inline std::string err154(const char* name,
                          const std::string& ctx) {
  return std::string("Dialogue154") + name + ":" + ctx;
}
// Tree / node / choice / variable / reference id:
// [a-z][a-z0-9_]* within the length cap.
inline bool valid_id154(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength154)
    return false;
  if (id.front() < 'a' || id.front() > 'z') return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '_';
    if (!ok) return false;
  }
  return true;
}
inline bool blank154(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free154(const std::string& text) {
  for (char c : text) {
    const unsigned char byte =
        static_cast<unsigned char>(c);
    if (byte < 0x20 || byte == 0x7f) return false;
  }
  return true;
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Condition154 {
  ConditionKind154 kind = ConditionKind154::Always;
  // Flag / numeric / quest / item id read from the
  // authored snapshot. Empty for always; empty for
  // any other kind is a MissingConditionRef
  // diagnostic, never silently treated as true.
  std::string ref_id;
  // Numeric comparisons only; every other kind must
  // keep Equal / 0 or it is an InvalidCondition.
  Comparator154 comparator = Comparator154::Equal;
  std::int64_t threshold = 0;
  bool operator==(const Condition154& o) const {
    return kind == o.kind && ref_id == o.ref_id &&
           comparator == o.comparator &&
           threshold == o.threshold;
  }
};

struct Choice154 {
  std::string id;
  std::string text;
  // Jump target node id in the same tree. Empty or
  // unknown is a DanglingJump diagnostic.
  std::string target_node_id;
  Condition154 condition;
  bool operator==(const Choice154& o) const {
    return id == o.id && text == o.text &&
           target_node_id == o.target_node_id &&
           condition == o.condition;
  }
};

struct Node154 {
  std::string id;
  std::string speaker;
  std::string text;
  // Fallthrough jump when no choice is taken;
  // empty = none. Unknown is a DanglingJump.
  std::string next_node_id;
  // Terminal nodes end the conversation and must
  // carry no choices and no fallthrough.
  bool terminal = false;
  std::vector<Choice154> choices;
  bool operator==(const Node154& o) const {
    return id == o.id && speaker == o.speaker &&
           text == o.text &&
           next_node_id == o.next_node_id &&
           terminal == o.terminal && choices == o.choices;
  }
};

struct Tree154 {
  std::string id;
  std::string title;
  std::string start_node_id;
  std::vector<Node154> nodes;
  // First row wins; later duplicates are a
  // DuplicateNodeId diagnostic, never silently used.
  const Node154* find_node(
      const std::string& node_id) const {
    for (const Node154& node : nodes)
      if (node.id == node_id) return &node;
    return nullptr;
  }
  bool operator==(const Tree154& o) const {
    return id == o.id && title == o.title &&
           start_node_id == o.start_node_id &&
           nodes == o.nodes;
  }
};

// One authored snapshot entry. Flag entries serve
// flag-set / flag-clear / quest-completed /
// has-item conditions; numeric entries serve
// numeric comparisons. The snapshot is authored
// data only: no quest, inventory or world state is
// contacted to fill it.
struct Variable154 {
  std::string id;
  VariableKind154 kind = VariableKind154::Flag;
  bool flag_value = false;
  std::int64_t numeric_value = 0;
  bool operator==(const Variable154& o) const {
    return id == o.id && kind == o.kind &&
           flag_value == o.flag_value &&
           numeric_value == o.numeric_value;
  }
};

struct State154 {
  std::size_t capacity = 16;  // authored tree rows
  std::size_t max_nodes_per_tree = 64;
  std::size_t max_choices_per_node = 8;
  std::size_t max_variables = 32;
  std::vector<Variable154> variables;
  std::vector<Tree154> trees;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateTreeId diagnostic, never silently used.
  const Tree154* find_tree(const std::string& id) const {
    for (const Tree154& tree : trees)
      if (tree.id == id) return &tree;
    return nullptr;
  }
  const Variable154* find_variable(
      const std::string& id) const {
    for (const Variable154& variable : variables)
      if (variable.id == id) return &variable;
    return nullptr;
  }
  bool operator==(const State154& o) const {
    return capacity == o.capacity &&
           max_nodes_per_tree == o.max_nodes_per_tree &&
           max_choices_per_node == o.max_choices_per_node &&
           max_variables == o.max_variables &&
           variables == o.variables && trees == o.trees &&
           authored_only == o.authored_only;
  }
};

inline State154 make_default_state154() { return State154(); }

inline Condition154 make_condition154(
    ConditionKind154 kind, const std::string& ref_id,
    Comparator154 comparator, std::int64_t threshold) {
  Condition154 condition;
  condition.kind = kind;
  condition.ref_id = ref_id;
  condition.comparator = comparator;
  condition.threshold = threshold;
  return condition;
}

inline Choice154 make_choice154(
    const std::string& id, const std::string& text,
    const std::string& target_node_id,
    const Condition154& condition) {
  Choice154 choice;
  choice.id = id;
  choice.text = text;
  choice.target_node_id = target_node_id;
  choice.condition = condition;
  return choice;
}

inline Node154 make_node154(const std::string& id,
                            const std::string& speaker,
                            const std::string& text,
                            const std::string& next_node_id,
                            bool terminal) {
  Node154 node;
  node.id = id;
  node.speaker = speaker;
  node.text = text;
  node.next_node_id = next_node_id;
  node.terminal = terminal;
  return node;
}

inline Tree154 make_tree154(const std::string& id,
                            const std::string& title,
                            const std::string& start_node_id) {
  Tree154 tree;
  tree.id = id;
  tree.title = title;
  tree.start_node_id = start_node_id;
  return tree;
}

inline Variable154 make_flag_variable154(
    const std::string& id, bool value) {
  Variable154 variable;
  variable.id = id;
  variable.kind = VariableKind154::Flag;
  variable.flag_value = value;
  return variable;
}

inline Variable154 make_numeric_variable154(
    const std::string& id, std::int64_t value) {
  Variable154 variable;
  variable.id = id;
  variable.kind = VariableKind154::Numeric;
  variable.numeric_value = value;
  return variable;
}

// Structural validation only. Duplicate ids,
// dangling jumps, trapped cycles, unreachable
// nodes, empty text and friends are diagnostics
// (below), not structural invalidity, so a
// diagnostic state still validates and
// round-trips.
inline std::string validate_state154(const State154& state) {
  if (!state.authored_only)
    return detail::err154("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxTrees154)
    return detail::err154(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_tree < 1 ||
      state.max_nodes_per_tree > kMaxNodesPerTree154)
    return detail::err154(
        "MaxNodesInvalid",
        "max_nodes_per_tree=" +
            std::to_string(state.max_nodes_per_tree));
  if (state.max_choices_per_node < 1 ||
      state.max_choices_per_node > kMaxChoicesPerNode154)
    return detail::err154(
        "MaxChoicesInvalid",
        "max_choices_per_node=" +
            std::to_string(state.max_choices_per_node));
  if (state.max_variables < 1 ||
      state.max_variables > kMaxVariables154)
    return detail::err154(
        "MaxVariablesInvalid",
        "max_variables=" +
            std::to_string(state.max_variables));
  if (state.trees.size() > kMaxTrees154)
    return detail::err154(
        "TreeCountOverCap",
        "count=" + std::to_string(state.trees.size()));
  if (state.variables.size() > kMaxVariables154)
    return detail::err154(
        "VariableCountOverCap",
        "count=" + std::to_string(state.variables.size()));
  for (const Variable154& variable : state.variables) {
    if (!detail::valid_id154(variable.id))
      return detail::err154("VariableIdInvalid",
                            "id=" + variable.id);
    if (variable.numeric_value < -1000000000000LL ||
        variable.numeric_value > 1000000000000LL)
      return detail::err154("VariableValueInvalid",
                            "id=" + variable.id);
  }
  for (const Tree154& tree : state.trees) {
    if (!detail::valid_id154(tree.id))
      return detail::err154("TreeIdInvalid",
                            "id=" + tree.id);
    if (tree.title.size() > kMaxTitleLength154 ||
        !detail::control_free154(tree.title))
      return detail::err154("TreeTitleInvalid",
                            "id=" + tree.id);
    if (!tree.start_node_id.empty() &&
        !detail::valid_id154(tree.start_node_id))
      return detail::err154(
          "StartNodeIdInvalid",
          "id=" + tree.id + ":start=" + tree.start_node_id);
    if (tree.nodes.size() > kMaxNodesPerTree154)
      return detail::err154(
          "NodeCountOverCap",
          "id=" + tree.id + ":count=" +
              std::to_string(tree.nodes.size()));
    for (const Node154& node : tree.nodes) {
      if (!detail::valid_id154(node.id))
        return detail::err154(
            "NodeIdInvalid",
            "id=" + tree.id + ":node=" + node.id);
      if (node.speaker.size() > kMaxSpeakerLength154 ||
          !detail::control_free154(node.speaker))
        return detail::err154(
            "SpeakerInvalid",
            "id=" + tree.id + ":node=" + node.id);
      if (node.text.size() > kMaxTextLength154 ||
          !detail::control_free154(node.text))
        return detail::err154(
            "NodeTextInvalid",
            "id=" + tree.id + ":node=" + node.id);
      if (!node.next_node_id.empty() &&
          !detail::valid_id154(node.next_node_id))
        return detail::err154(
            "NextNodeIdInvalid",
            "id=" + tree.id + ":node=" + node.id +
                ":next=" + node.next_node_id);
      if (node.choices.size() > kMaxChoicesPerNode154)
        return detail::err154(
            "ChoiceCountOverCap",
            "id=" + tree.id + ":node=" + node.id +
                ":count=" +
                std::to_string(node.choices.size()));
      for (const Choice154& choice : node.choices) {
        if (!detail::valid_id154(choice.id))
          return detail::err154(
              "ChoiceIdInvalid",
              "id=" + tree.id + ":node=" + node.id +
                  ":choice=" + choice.id);
        if (choice.text.size() > kMaxChoiceTextLength154 ||
            !detail::control_free154(choice.text))
          return detail::err154(
              "ChoiceTextInvalid",
              "id=" + tree.id + ":node=" + node.id +
                  ":choice=" + choice.id);
        if (!choice.target_node_id.empty() &&
            !detail::valid_id154(choice.target_node_id))
          return detail::err154(
              "ChoiceTargetInvalid",
              "id=" + tree.id + ":node=" + node.id +
                  ":choice=" + choice.id + ":target=" +
                  choice.target_node_id);
        if (!choice.condition.ref_id.empty() &&
            !detail::valid_id154(choice.condition.ref_id))
          return detail::err154(
              "ConditionRefInvalid",
              "id=" + tree.id + ":node=" + node.id +
                  ":choice=" + choice.id + ":ref=" +
                  choice.condition.ref_id);
        if (choice.condition.threshold < -1000000000000LL ||
            choice.condition.threshold > 1000000000000LL)
          return detail::err154(
              "ConditionThresholdInvalid",
              "id=" + tree.id + ":node=" + node.id +
                  ":choice=" + choice.id);
      }
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic154 {
  DiagnosticKind154 kind = DiagnosticKind154::EmptyTree;
  std::string subject;    // tree id, or table/variables
  std::string reference;  // defect field / id named
  std::size_t index = 0;       // tree / variable row
  std::size_t sub_index = 0;   // node row
  std::size_t choice_index = 0;  // choice row
  std::string detail;          // full named line
};

namespace detail {
inline Diagnostic154 make_diagnostic154(
    DiagnosticKind154 kind, const std::string& subject,
    const std::string& reference, std::size_t index,
    std::size_t sub_index, std::size_t choice_index,
    const std::string& extra) {
  Diagnostic154 diagnostic;
  diagnostic.kind = kind;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.choice_index = choice_index;
  diagnostic.detail =
      err154(diagnostic_kind_name154(kind),
             "tree=" + subject + ":field=" + reference +
                 ":" + extra);
  return diagnostic;
}

// Distinct node ids of a tree in authored order,
// first row wins.
inline std::vector<std::string> distinct_node_ids154(
    const Tree154& tree) {
  std::vector<std::string> ids;
  std::set<std::string> seen;
  for (const Node154& node : tree.nodes)
    if (seen.insert(node.id).second) ids.push_back(node.id);
  return ids;
}

// Authored jump edges of one node to existing
// nodes: fallthrough first, then choice targets,
// duplicates removed. Dangling targets are not
// edges (they are diagnosed, never followed).
inline std::vector<std::string> jump_edges154(
    const Tree154& tree, const Node154& node) {
  std::vector<std::string> edges;
  std::set<std::string> seen;
  if (!node.next_node_id.empty() &&
      tree.find_node(node.next_node_id) != nullptr &&
      seen.insert(node.next_node_id).second)
    edges.push_back(node.next_node_id);
  for (const Choice154& choice : node.choices) {
    if (!choice.target_node_id.empty() &&
        tree.find_node(choice.target_node_id) != nullptr &&
        seen.insert(choice.target_node_id).second)
      edges.push_back(choice.target_node_id);
  }
  return edges;
}

// Nodes reachable from one node over authored jump
// edges, including the node itself.
inline std::set<std::string> reachable_from154(
    const Tree154& tree, const std::string& from) {
  std::set<std::string> reached;
  if (tree.find_node(from) == nullptr) return reached;
  std::vector<std::string> stack;
  stack.push_back(from);
  reached.insert(from);
  while (!stack.empty()) {
    const std::string current = stack.back();
    stack.pop_back();
    const Node154* node = tree.find_node(current);
    if (node == nullptr) continue;
    for (const std::string& edge :
         jump_edges154(tree, *node)) {
      if (reached.insert(edge).second) stack.push_back(edge);
    }
  }
  return reached;
}

// The mutually-reachable group around one node
// when it stands on a jump cycle (a self jump
// counts); empty when it does not. Group members
// come back in authored order.
inline std::vector<std::string> cycle_group154(
    const Tree154& tree, const std::string& id) {
  const Node154* node = tree.find_node(id);
  if (node == nullptr) return std::vector<std::string>();
  bool self_jump = false;
  for (const std::string& edge : jump_edges154(tree, *node))
    if (edge == id) self_jump = true;
  const std::set<std::string> forward =
      reachable_from154(tree, id);
  std::vector<std::string> group;
  for (const std::string& other :
       distinct_node_ids154(tree)) {
    if (forward.count(other) == 0) continue;
    if (other == id) {
      group.push_back(other);
      continue;
    }
    if (reachable_from154(tree, other).count(id) != 0)
      group.push_back(other);
  }
  if (group.size() < 2 && !self_jump)
    return std::vector<std::string>();
  return group;
}

// A cycle group is trapped when no authored edge
// leaves it and no member is terminal: a player
// entering it could never leave or end. A hub
// cycle with an exit edge is legitimate dialogue
// and is never diagnosed.
inline bool cycle_trapped154(
    const Tree154& tree,
    const std::vector<std::string>& group) {
  const std::set<std::string> members(group.begin(),
                                      group.end());
  for (const std::string& member : group) {
    const Node154* node = tree.find_node(member);
    if (node == nullptr) continue;
    if (node->terminal) return false;
    for (const std::string& edge :
         jump_edges154(tree, *node))
      if (members.count(edge) == 0) return false;
  }
  return true;
}

inline bool condition_shape_invalid154(
    const Condition154& condition) {
  switch (condition.kind) {
    case ConditionKind154::Always:
      return !condition.ref_id.empty() ||
             condition.comparator != Comparator154::Equal ||
             condition.threshold != 0;
    case ConditionKind154::Numeric:
      return condition.threshold < -kMaxThreshold154 ||
             condition.threshold > kMaxThreshold154;
    case ConditionKind154::FlagSet:
    case ConditionKind154::FlagClear:
    case ConditionKind154::QuestCompleted:
    case ConditionKind154::HasItem:
      return condition.comparator != Comparator154::Equal ||
             condition.threshold != 0;
  }
  return true;
}

// The snapshot kind a condition reads, or false
// for always (reads nothing).
inline bool condition_variable_kind154(
    ConditionKind154 kind, VariableKind154* out) {
  switch (kind) {
    case ConditionKind154::Always:
      return false;
    case ConditionKind154::Numeric:
      *out = VariableKind154::Numeric;
      return true;
    case ConditionKind154::FlagSet:
    case ConditionKind154::FlagClear:
    case ConditionKind154::QuestCompleted:
    case ConditionKind154::HasItem:
      *out = VariableKind154::Flag;
      return true;
  }
  return false;
}

inline std::string condition_signature154(
    const Choice154& choice) {
  return choice.target_node_id + "|" +
         condition_kind_name154(choice.condition.kind) +
         "|" + choice.condition.ref_id + "|" +
         comparator_name154(choice.condition.comparator) +
         "|" + std::to_string(choice.condition.threshold);
}
}  // namespace detail

inline std::vector<Diagnostic154> diagnostics154(
    const State154& state) {
  std::vector<Diagnostic154> out;
  if (state.trees.size() > state.capacity) {
    out.push_back(detail::make_diagnostic154(
        DiagnosticKind154::CapacityExceeded, "table",
        "capacity", state.trees.size(), 0, 0,
        "trees=" + std::to_string(state.trees.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  if (state.variables.size() > state.max_variables) {
    out.push_back(detail::make_diagnostic154(
        DiagnosticKind154::CapacityExceeded, "variables",
        "max_variables", state.variables.size(), 0, 0,
        "variables=" +
            std::to_string(state.variables.size()) +
            ":max_variables=" +
            std::to_string(state.max_variables)));
  }
  {
    std::set<std::string> seen_variables;
    for (std::size_t i = 0; i < state.variables.size();
         ++i) {
      const Variable154& variable = state.variables[i];
      if (!seen_variables.insert(variable.id).second) {
        out.push_back(detail::make_diagnostic154(
            DiagnosticKind154::DuplicateVariableId,
            "variables", variable.id, i, 0, 0,
            "row=" + std::to_string(i)));
      }
    }
  }
  std::set<std::string> seen_trees;
  for (std::size_t i = 0; i < state.trees.size(); ++i) {
    const Tree154& tree = state.trees[i];
    if (!seen_trees.insert(tree.id).second) {
      out.push_back(detail::make_diagnostic154(
          DiagnosticKind154::DuplicateTreeId, tree.id, "id",
          i, 0, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (tree.nodes.size() > state.max_nodes_per_tree) {
      out.push_back(detail::make_diagnostic154(
          DiagnosticKind154::CapacityExceeded, tree.id,
          "nodes", i, 0, 0,
          "nodes=" + std::to_string(tree.nodes.size()) +
              ":max_nodes_per_tree=" +
              std::to_string(state.max_nodes_per_tree)));
    }
    if (detail::blank154(tree.title)) {
      out.push_back(detail::make_diagnostic154(
          DiagnosticKind154::EmptyTreeTitle, tree.id,
          "title", i, 0, 0, "title=empty"));
    }
    if (tree.nodes.empty()) {
      out.push_back(detail::make_diagnostic154(
          DiagnosticKind154::EmptyTree, tree.id, "nodes", i,
          0, 0, "nodes=0"));
      continue;
    }
    const bool start_known =
        !tree.start_node_id.empty() &&
        tree.find_node(tree.start_node_id) != nullptr;
    if (!start_known) {
      out.push_back(detail::make_diagnostic154(
          DiagnosticKind154::MissingStartNode, tree.id,
          "start", i, 0, 0,
          "start=" + (tree.start_node_id.empty()
                          ? std::string("empty")
                          : tree.start_node_id)));
    }
    std::set<std::string> seen_nodes;
    for (std::size_t j = 0; j < tree.nodes.size(); ++j) {
      const Node154& node = tree.nodes[j];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic154(
            DiagnosticKind154::DuplicateNodeId, tree.id,
            node.id, i, j, 0,
            "node_row=" + std::to_string(j)));
        continue;  // duplicate rows are not re-diagnosed
      }
      if (node.choices.size() > state.max_choices_per_node) {
        out.push_back(detail::make_diagnostic154(
            DiagnosticKind154::CapacityExceeded, tree.id,
            node.id + ":choices", i, j, 0,
            "choices=" +
                std::to_string(node.choices.size()) +
                ":max_choices_per_node=" +
                std::to_string(state.max_choices_per_node)));
      }
      if (detail::blank154(node.speaker)) {
        out.push_back(detail::make_diagnostic154(
            DiagnosticKind154::EmptySpeaker, tree.id,
            node.id + ":speaker", i, j, 0, "speaker=empty"));
      }
      if (detail::blank154(node.text)) {
        out.push_back(detail::make_diagnostic154(
            DiagnosticKind154::EmptyNodeText, tree.id,
            node.id + ":text", i, j, 0, "text=empty"));
      }
      const bool has_branches =
          !node.choices.empty() || !node.next_node_id.empty();
      if (node.terminal && has_branches) {
        out.push_back(detail::make_diagnostic154(
            DiagnosticKind154::TerminalWithBranches, tree.id,
            node.id, i, j, 0,
            "choices=" + std::to_string(node.choices.size()) +
                ":next=" +
                (node.next_node_id.empty()
                     ? std::string("empty")
                     : node.next_node_id)));
      } else if (!node.terminal && !has_branches) {
        out.push_back(detail::make_diagnostic154(
            DiagnosticKind154::DeadEndNode, tree.id, node.id,
            i, j, 0, "choices=0:next=empty:terminal=false"));
      }
      if (!node.next_node_id.empty() &&
          tree.find_node(node.next_node_id) == nullptr) {
        out.push_back(detail::make_diagnostic154(
            DiagnosticKind154::DanglingJump, tree.id,
            node.id + ":next:" + node.next_node_id, i, j, 0,
            "next=unknown"));
      }
      std::set<std::string> choice_ids;
      std::set<std::string> branch_signatures;
      for (std::size_t k = 0; k < node.choices.size();
           ++k) {
        const Choice154& choice = node.choices[k];
        const std::string where = node.id + "/" + choice.id;
        if (!choice_ids.insert(choice.id).second) {
          out.push_back(detail::make_diagnostic154(
              DiagnosticKind154::DuplicateChoiceId, tree.id,
              where, i, j, k,
              "choice_row=" + std::to_string(k)));
        }
        if (!branch_signatures
                 .insert(detail::condition_signature154(choice))
                 .second) {
          out.push_back(detail::make_diagnostic154(
              DiagnosticKind154::DuplicateBranch, tree.id,
              where, i, j, k,
              "target=" + choice.target_node_id +
                  ":condition=" +
                  condition_kind_name154(choice.condition.kind) +
                  ":" + choice.condition.ref_id));
        }
        if (detail::blank154(choice.text)) {
          out.push_back(detail::make_diagnostic154(
              DiagnosticKind154::EmptyChoiceText, tree.id,
              where + ":text", i, j, k, "text=empty"));
        }
        if (choice.target_node_id.empty() ||
            tree.find_node(choice.target_node_id) ==
                nullptr) {
          out.push_back(detail::make_diagnostic154(
              DiagnosticKind154::DanglingJump, tree.id,
              where + ":target:" +
                  (choice.target_node_id.empty()
                       ? std::string("empty")
                       : choice.target_node_id),
              i, j, k, "target=unknown"));
        }
        const Condition154& condition = choice.condition;
        if (condition.kind != ConditionKind154::Always &&
            condition.ref_id.empty()) {
          out.push_back(detail::make_diagnostic154(
              DiagnosticKind154::MissingConditionRef, tree.id,
              where + ":ref", i, j, k,
              "condition=" +
                  std::string(
                      condition_kind_name154(condition.kind)) +
                  ":ref=empty"));
        }
        if (detail::condition_shape_invalid154(condition)) {
          out.push_back(detail::make_diagnostic154(
              DiagnosticKind154::InvalidCondition, tree.id,
              where + ":condition", i, j, k,
              "condition=" +
                  std::string(
                      condition_kind_name154(condition.kind)) +
                  ":ref=" + condition.ref_id +
                  ":comparator=" +
                  comparator_name154(condition.comparator) +
                  ":threshold=" +
                  std::to_string(condition.threshold)));
        }
        VariableKind154 wanted = VariableKind154::Flag;
        if (detail::condition_variable_kind154(
                condition.kind, &wanted) &&
            !condition.ref_id.empty()) {
          const Variable154* variable =
              state.find_variable(condition.ref_id);
          if (variable == nullptr ||
              variable->kind != wanted) {
            out.push_back(detail::make_diagnostic154(
                DiagnosticKind154::MissingConditionVariable,
                tree.id, where + ":variable:" + condition.ref_id,
                i, j, k,
                std::string("variable=") +
                    (variable == nullptr
                         ? "missing"
                         : variable_kind_name154(variable->kind)) +
                    ":wanted=" +
                    variable_kind_name154(wanted)));
          }
        }
      }
    }
    // One trapped-cycle diagnostic per trapped group,
    // subject its first authored member. Legitimate
    // hub cycles with an exit are not diagnosed.
    std::set<std::string> cycle_reported;
    for (const std::string& id :
         detail::distinct_node_ids154(tree)) {
      if (cycle_reported.count(id) != 0) continue;
      const std::vector<std::string> group =
          detail::cycle_group154(tree, id);
      if (group.empty()) continue;
      for (const std::string& member : group)
        cycle_reported.insert(member);
      if (!detail::cycle_trapped154(tree, group)) continue;
      std::string members;
      for (const std::string& member : group) {
        if (!members.empty()) members += ",";
        members += member;
      }
      std::size_t row = 0;
      for (std::size_t j = 0; j < tree.nodes.size(); ++j)
        if (tree.nodes[j].id == group.front()) row = j;
      out.push_back(detail::make_diagnostic154(
          DiagnosticKind154::TrappedCycle, tree.id, members,
          i, row, 0, "cycle=" + members + ":exit=none"));
    }
    if (start_known) {
      const std::set<std::string> reached =
          detail::reachable_from154(tree, tree.start_node_id);
      for (std::size_t j = 0; j < tree.nodes.size(); ++j) {
        const Node154& node = tree.nodes[j];
        bool first_row = true;
        for (std::size_t earlier = 0; earlier < j; ++earlier)
          if (tree.nodes[earlier].id == node.id)
            first_row = false;
        if (!first_row) continue;
        if (reached.count(node.id) == 0) {
          out.push_back(detail::make_diagnostic154(
              DiagnosticKind154::UnreachableNode, tree.id,
              node.id, i, j, 0,
              "start=" + tree.start_node_id));
        }
      }
    }
  }
  return out;
}

inline std::size_t diagnostic_count154(
    const State154& state) {
  return diagnostics154(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. Branch
// availability is withheld by name when the choice
// carries an availability-affecting diagnostic; it
// is never guessed available or unavailable.
struct ChoiceEvaluation154 {
  std::string tree_id;
  std::string node_id;
  std::string choice_id;
  bool known = false;
  bool withheld = true;
  bool available = false;  // only when not withheld
  std::string target_node_id;
  std::string condition;  // authored condition line
  std::string status;     // available/unavailable/named
};

inline std::string condition_line154(
    const Condition154& condition) {
  std::string line = condition_kind_name154(condition.kind);
  if (condition.kind == ConditionKind154::Always)
    return line;
  line += "(" + condition.ref_id;
  if (condition.kind == ConditionKind154::Numeric) {
    line += " ";
    line += comparator_name154(condition.comparator);
    line += " " + std::to_string(condition.threshold);
  }
  line += ")";
  return line;
}

inline ChoiceEvaluation154 evaluate_choice154(
    const State154& state, const std::string& tree_id,
    const std::string& node_id,
    const std::string& choice_id) {
  ChoiceEvaluation154 evaluation;
  evaluation.tree_id = tree_id;
  evaluation.node_id = node_id;
  evaluation.choice_id = choice_id;
  const Tree154* tree = state.find_tree(tree_id);
  const Node154* node =
      tree == nullptr ? nullptr : tree->find_node(node_id);
  const Choice154* choice = nullptr;
  if (node != nullptr) {
    for (const Choice154& candidate : node->choices)
      if (candidate.id == choice_id) {
        choice = &candidate;
        break;
      }
  }
  if (choice == nullptr) {
    evaluation.status = detail::err154(
        "EvaluationWithheld",
        "tree=" + tree_id + ":node=" + node_id +
            ":choice=" + choice_id +
            ":reason=UnknownChoice");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.target_node_id = choice->target_node_id;
  evaluation.condition = condition_line154(choice->condition);
  std::string withheld_reason;
  std::size_t tree_rows = 0;
  for (const Tree154& row : state.trees)
    if (row.id == tree_id) ++tree_rows;
  std::size_t node_rows = 0;
  for (const Node154& row : tree->nodes)
    if (row.id == node_id) ++node_rows;
  std::size_t choice_rows = 0;
  for (const Choice154& row : node->choices)
    if (row.id == choice_id) ++choice_rows;
  if (tree_rows > 1)
    withheld_reason = "DuplicateTreeId";
  else if (node_rows > 1)
    withheld_reason = "DuplicateNodeId";
  else if (choice_rows > 1)
    withheld_reason = "DuplicateChoiceId";
  if (withheld_reason.empty()) {
    const std::string where = node_id + "/" + choice_id;
    for (const Diagnostic154& diagnostic :
         diagnostics154(state)) {
      if (diagnostic.subject != tree_id) continue;
      const bool mine =
          diagnostic.reference.compare(
              0, where.size(), where) == 0 &&
          (diagnostic.reference.size() == where.size() ||
           diagnostic.reference[where.size()] == ':');
      if (!mine) continue;
      switch (diagnostic.kind) {
        case DiagnosticKind154::DanglingJump:
        case DiagnosticKind154::DuplicateBranch:
        case DiagnosticKind154::MissingConditionRef:
        case DiagnosticKind154::InvalidCondition:
        case DiagnosticKind154::MissingConditionVariable:
          withheld_reason =
              diagnostic_kind_name154(diagnostic.kind);
          break;
        default:
          break;
      }
      if (!withheld_reason.empty()) break;
    }
  }
  if (!withheld_reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err154(
        "EvaluationWithheld",
        "tree=" + tree_id + ":node=" + node_id +
            ":choice=" + choice_id +
            ":reason=" + withheld_reason);
    return evaluation;
  }
  const Condition154& condition = choice->condition;
  bool available = false;
  switch (condition.kind) {
    case ConditionKind154::Always:
      available = true;
      break;
    case ConditionKind154::FlagSet:
    case ConditionKind154::QuestCompleted:
    case ConditionKind154::HasItem: {
      const Variable154* variable =
          state.find_variable(condition.ref_id);
      available = variable != nullptr && variable->flag_value;
      break;
    }
    case ConditionKind154::FlagClear: {
      const Variable154* variable =
          state.find_variable(condition.ref_id);
      available =
          variable != nullptr && !variable->flag_value;
      break;
    }
    case ConditionKind154::Numeric: {
      const Variable154* variable =
          state.find_variable(condition.ref_id);
      available = variable != nullptr &&
                  compare154(condition.comparator,
                             variable->numeric_value,
                             condition.threshold);
      break;
    }
  }
  evaluation.withheld = false;
  evaluation.available = available;
  evaluation.status = available ? "available" : "unavailable";
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct NodeRow154 {
  std::string tree_id;
  std::string node_id;
  std::string speaker;
  bool reachable = false;
  bool start = false;
  bool terminal = false;
  std::size_t choice_count = 0;
  std::size_t available_count = 0;
  std::size_t unavailable_count = 0;
  std::size_t withheld_count = 0;
  std::string next_node_id;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<NodeRow154> node_rows154(
    const State154& state) {
  const std::vector<Diagnostic154> diagnostics =
      diagnostics154(state);
  std::vector<NodeRow154> rows;
  std::set<std::string> seen_trees;
  for (std::size_t i = 0; i < state.trees.size(); ++i) {
    const Tree154& tree = state.trees[i];
    const bool duplicate_tree =
        !seen_trees.insert(tree.id).second;
    std::size_t tree_rows = 0;
    for (const Tree154& row : state.trees)
      if (row.id == tree.id) ++tree_rows;
    const bool start_known =
        !tree.start_node_id.empty() &&
        tree.find_node(tree.start_node_id) != nullptr;
    const std::set<std::string> reached =
        start_known ? detail::reachable_from154(
                          tree, tree.start_node_id)
                    : std::set<std::string>();
    for (std::size_t j = 0; j < tree.nodes.size(); ++j) {
      const Node154& node = tree.nodes[j];
      NodeRow154 row;
      row.tree_id = tree.id;
      row.node_id = node.id;
      row.speaker = node.speaker;
      row.reachable = reached.count(node.id) != 0;
      row.start = node.id == tree.start_node_id;
      row.terminal = node.terminal;
      row.choice_count = node.choices.size();
      row.next_node_id = node.next_node_id;
      std::set<std::string> seen_choices;
      for (const Choice154& choice : node.choices) {
        if (!seen_choices.insert(choice.id).second) {
          ++row.withheld_count;
          continue;
        }
        const ChoiceEvaluation154 evaluation =
            evaluate_choice154(state, tree.id, node.id,
                               choice.id);
        if (evaluation.withheld)
          ++row.withheld_count;
        else if (evaluation.available)
          ++row.available_count;
        else
          ++row.unavailable_count;
      }
      row.status = "ok";
      for (const Diagnostic154& diagnostic : diagnostics) {
        const bool node_scoped =
            diagnostic.kind ==
                DiagnosticKind154::DuplicateNodeId ||
            diagnostic.kind ==
                DiagnosticKind154::DanglingJump ||
            diagnostic.kind ==
                DiagnosticKind154::TrappedCycle ||
            diagnostic.kind ==
                DiagnosticKind154::UnreachableNode ||
            diagnostic.kind ==
                DiagnosticKind154::EmptySpeaker ||
            diagnostic.kind ==
                DiagnosticKind154::EmptyNodeText ||
            diagnostic.kind ==
                DiagnosticKind154::DeadEndNode ||
            diagnostic.kind ==
                DiagnosticKind154::TerminalWithBranches;
        bool trapped_member = false;
        if (diagnostic.kind ==
            DiagnosticKind154::TrappedCycle) {
          std::size_t begin = 0;
          while (begin <= diagnostic.reference.size()) {
            const std::size_t comma =
                diagnostic.reference.find(',', begin);
            const std::string member =
                diagnostic.reference.substr(
                    begin, comma == std::string::npos
                               ? std::string::npos
                               : comma - begin);
            if (member == node.id) trapped_member = true;
            if (comma == std::string::npos) break;
            begin = comma + 1;
          }
        }
        const bool mine =
            diagnostic.index == i &&
            diagnostic.subject == tree.id &&
            (trapped_member ||
            ((node_scoped && diagnostic.sub_index == j) ||
             diagnostic.reference == node.id ||
             diagnostic.reference.compare(
                 0, node.id.size() + 1, node.id + ":") == 0 ||
             diagnostic.reference.compare(
                 0, node.id.size() + 1, node.id + "/") == 0));
        if (mine) {
          row.status = diagnostic_kind_name154(diagnostic.kind);
          break;
        }
      }
      if ((duplicate_tree || tree_rows > 1) &&
          row.status == "ok")
        row.status = "DuplicateTreeId";
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary154 {
  std::size_t tree_count = 0;
  std::size_t distinct_tree_count = 0;
  std::size_t node_count = 0;  // distinct first rows
  std::size_t reachable_count = 0;
  std::size_t unreachable_count = 0;
  std::size_t terminal_count = 0;
  std::size_t choice_count = 0;
  std::size_t available_count = 0;
  std::size_t unavailable_count = 0;
  std::size_t withheld_count = 0;
  std::size_t variable_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t graph_count = 0;
  std::size_t condition_count = 0;
  std::size_t text_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary154 summary154(const State154& state) {
  Summary154 summary;
  summary.tree_count = state.trees.size();
  summary.variable_count = state.variables.size();
  std::set<std::string> seen_trees;
  for (const Tree154& tree : state.trees) {
    if (!seen_trees.insert(tree.id).second) continue;
    ++summary.distinct_tree_count;
    const bool start_known =
        !tree.start_node_id.empty() &&
        tree.find_node(tree.start_node_id) != nullptr;
    const std::set<std::string> reached =
        start_known ? detail::reachable_from154(
                          tree, tree.start_node_id)
                    : std::set<std::string>();
    std::set<std::string> seen_nodes;
    for (const Node154& node : tree.nodes) {
      if (!seen_nodes.insert(node.id).second) continue;
      ++summary.node_count;
      if (reached.count(node.id) != 0)
        ++summary.reachable_count;
      else if (start_known)
        ++summary.unreachable_count;
      if (node.terminal) ++summary.terminal_count;
      summary.choice_count += node.choices.size();
      std::set<std::string> seen_choices;
      for (const Choice154& choice : node.choices) {
        if (!seen_choices.insert(choice.id).second) {
          ++summary.withheld_count;
          continue;
        }
        const ChoiceEvaluation154 evaluation =
            evaluate_choice154(state, tree.id, node.id,
                               choice.id);
        if (evaluation.withheld)
          ++summary.withheld_count;
        else if (evaluation.available)
          ++summary.available_count;
        else
          ++summary.unavailable_count;
      }
    }
  }
  const std::vector<Diagnostic154> diagnostics =
      diagnostics154(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic154& diagnostic : diagnostics) {
    switch (diagnostic.kind) {
      case DiagnosticKind154::EmptyTree:
      case DiagnosticKind154::MissingStartNode:
      case DiagnosticKind154::DanglingJump:
      case DiagnosticKind154::TrappedCycle:
      case DiagnosticKind154::UnreachableNode:
      case DiagnosticKind154::DeadEndNode:
      case DiagnosticKind154::TerminalWithBranches:
      case DiagnosticKind154::DuplicateBranch:
        ++summary.graph_count;
        break;
      case DiagnosticKind154::MissingConditionRef:
      case DiagnosticKind154::InvalidCondition:
      case DiagnosticKind154::MissingConditionVariable:
        ++summary.condition_count;
        break;
      case DiagnosticKind154::EmptyTreeTitle:
      case DiagnosticKind154::EmptySpeaker:
      case DiagnosticKind154::EmptyNodeText:
      case DiagnosticKind154::EmptyChoiceText:
        ++summary.text_count;
        break;
      default:
        break;
    }
  }
  summary.status =
      diagnostics.empty() ? "ok" : "diagnostics";
  return summary;
}

// ---- Authored demo ---------------------------------
// Three tree rows / two distinct trees, exactly
// five diagnostics: broken_talk jumps to a missing
// ghost_node, loop_a / loop_b form one trapped
// cycle with no exit, orphan is unreachable, quiet
// has empty node text, and a duplicate keeper_talk
// row stands last. The clean tree reads greet with
// three available branches (flag keeper_met set,
// numeric crew_trust 40 >= 30, always leave),
// offer with buy unavailable (40 >= 50 is false)
// and decline available, farewell terminal.
// Healing removes the dangling branch, ends the
// trapped cycle at a disclosed terminal, drops the
// unreachable node, authors disclosed placeholder
// text and drops the duplicate: summary ok, two
// trees, nine nodes all reachable, three
// terminals, seven choices, six available, one
// unavailable, none withheld.
inline State154 make_demo_state154() {
  State154 state;
  state.capacity = 16;
  state.max_nodes_per_tree = 64;
  state.max_choices_per_node = 8;
  state.max_variables = 32;
  state.variables.push_back(
      make_flag_variable154("keeper_met", true));
  state.variables.push_back(
      make_numeric_variable154("crew_trust", 40));
  state.variables.push_back(
      make_flag_variable154("harbor_bell_rung", false));
  state.variables.push_back(
      make_flag_variable154("harbor_intro_done", true));

  Tree154 keeper =
      make_tree154("keeper_talk", "Keeper talk", "greet");
  Node154 greet = make_node154(
      "greet", "Keeper",
      "Morning. The crates are stacked, so ask away.", "",
      false);
  greet.choices.push_back(make_choice154(
      "ask_supplies", "Ask about the supplies", "supplies",
      make_condition154(ConditionKind154::FlagSet,
                        "keeper_met", Comparator154::Equal,
                        0)));
  greet.choices.push_back(make_choice154(
      "ask_trust", "Ask whether the crew trusts us",
      "trust",
      make_condition154(ConditionKind154::Numeric,
                        "crew_trust",
                        Comparator154::GreaterEqual, 30)));
  greet.choices.push_back(make_choice154(
      "leave", "Leave for now", "farewell",
      make_condition154(ConditionKind154::Always, "",
                        Comparator154::Equal, 0)));
  Node154 supplies = make_node154(
      "supplies", "Keeper",
      "Barrels, rope and lamp oil, if you can pay.",
      "offer", false);
  Node154 offer = make_node154(
      "offer", "Keeper", "Fifty trust buys the lot.", "",
      false);
  offer.choices.push_back(make_choice154(
      "buy", "Buy the supplies", "farewell",
      make_condition154(ConditionKind154::Numeric,
                        "crew_trust",
                        Comparator154::GreaterEqual, 50)));
  offer.choices.push_back(make_choice154(
      "decline", "Not today", "farewell",
      make_condition154(ConditionKind154::Always, "",
                        Comparator154::Equal, 0)));
  Node154 trust = make_node154(
      "trust", "Keeper",
      "The crew trusts you enough to talk plainly.",
      "farewell", false);
  Node154 farewell = make_node154(
      "farewell", "Keeper", "Mind the wet planks.", "",
      true);
  keeper.nodes.push_back(greet);
  keeper.nodes.push_back(supplies);
  keeper.nodes.push_back(offer);
  keeper.nodes.push_back(trust);
  keeper.nodes.push_back(farewell);

  Tree154 broken =
      make_tree154("broken_talk", "Broken talk", "start");
  Node154 start = make_node154(
      "start", "Keeper", "This tree was authored badly.",
      "", false);
  start.choices.push_back(make_choice154(
      "go_missing", "Follow the missing jump", "ghost_node",
      make_condition154(ConditionKind154::Always, "",
                        Comparator154::Equal, 0)));
  start.choices.push_back(make_choice154(
      "enter_loop", "Enter the loop", "loop_a",
      make_condition154(ConditionKind154::Always, "",
                        Comparator154::Equal, 0)));
  start.choices.push_back(make_choice154(
      "go_quiet", "Visit the quiet corner", "quiet",
      make_condition154(ConditionKind154::Always, "",
                        Comparator154::Equal, 0)));
  Node154 loop_a = make_node154(
      "loop_a", "Keeper", "Round and round.", "loop_b",
      false);
  Node154 loop_b = make_node154(
      "loop_b", "Keeper", "And round again.", "loop_a",
      false);
  Node154 orphan = make_node154(
      "orphan", "Keeper", "Nobody can reach this line.",
      "", true);
  Node154 quiet =
      make_node154("quiet", "Keeper", "", "", true);
  broken.nodes.push_back(start);
  broken.nodes.push_back(loop_a);
  broken.nodes.push_back(loop_b);
  broken.nodes.push_back(orphan);
  broken.nodes.push_back(quiet);

  state.trees.push_back(keeper);
  state.trees.push_back(broken);
  state.trees.push_back(keeper);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte154(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text154(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte =
        static_cast<unsigned char>(c);
    if (safe_byte154(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text154(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte154(static_cast<unsigned char>(c)))
        return false;
      decoded += c;
      ++i;
      continue;
    }
    if (i + 2 >= encoded.size()) return false;
    const auto hex_value = [](char h) -> int {
      if (h >= '0' && h <= '9') return h - '0';
      if (h >= 'A' && h <= 'F') return h - 'A' + 10;
      return -1;  // lowercase escape: non-canonical
    };
    const int hi = hex_value(encoded[i + 1]);
    const int lo = hex_value(encoded[i + 2]);
    if (hi < 0 || lo < 0) return false;
    const unsigned char byte =
        static_cast<unsigned char>(hi * 16 + lo);
    if (safe_byte154(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines154(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t begin = 0;
  while (begin < text.size()) {
    const std::size_t nl = text.find('\n', begin);
    if (nl == std::string::npos) {
      lines.push_back(text.substr(begin));
      break;
    }
    lines.push_back(text.substr(begin, nl - begin));
    begin = nl + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields154(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t begin = 0;
  while (begin <= line.size()) {
    const std::size_t space = line.find(' ', begin);
    if (space == std::string::npos) {
      fields.push_back(line.substr(begin));
      break;
    }
    fields.push_back(line.substr(begin, space - begin));
    begin = space + 1;
  }
  return fields;
}
inline bool field_value154(
    const std::vector<std::string>& fields, std::size_t at,
    const char* key, std::string* value) {
  if (at >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[at].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[at].substr(prefix.size());
  return true;
}
// Canonical unsigned decimal: no sign, no leading
// zeros, bounded digits.
inline bool parse_u64_154(const std::string& text,
                          std::uint64_t* out) {
  if (text.empty() || text.size() > 19) return false;
  std::uint64_t value = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    value = value * 10 + static_cast<std::uint64_t>(c - '0');
  }
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_i64_154(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_154(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag154(const std::string& text,
                          bool* out) {
  if (text == "0") {
    *out = false;
    return true;
  }
  if (text == "1") {
    *out = true;
    return true;
  }
  return false;
}
inline std::string malformed154(const std::string& where) {
  return err154("Malformed", where);
}
inline bool condition_kind_from154(const std::string& name,
                                   ConditionKind154* out) {
  if (name == "always") {
    *out = ConditionKind154::Always;
    return true;
  }
  if (name == "flag_set") {
    *out = ConditionKind154::FlagSet;
    return true;
  }
  if (name == "flag_clear") {
    *out = ConditionKind154::FlagClear;
    return true;
  }
  if (name == "numeric") {
    *out = ConditionKind154::Numeric;
    return true;
  }
  if (name == "quest_completed") {
    *out = ConditionKind154::QuestCompleted;
    return true;
  }
  if (name == "has_item") {
    *out = ConditionKind154::HasItem;
    return true;
  }
  return false;
}
inline bool comparator_from154(const std::string& name,
                               Comparator154* out) {
  if (name == "eq") {
    *out = Comparator154::Equal;
    return true;
  }
  if (name == "ne") {
    *out = Comparator154::NotEqual;
    return true;
  }
  if (name == "lt") {
    *out = Comparator154::Less;
    return true;
  }
  if (name == "le") {
    *out = Comparator154::LessEqual;
    return true;
  }
  if (name == "gt") {
    *out = Comparator154::Greater;
    return true;
  }
  if (name == "ge") {
    *out = Comparator154::GreaterEqual;
    return true;
  }
  return false;
}
inline bool variable_kind_from154(const std::string& name,
                                  VariableKind154* out) {
  if (name == "flag") {
    *out = VariableKind154::Flag;
    return true;
  }
  if (name == "numeric") {
    *out = VariableKind154::Numeric;
    return true;
  }
  return false;
}
}  // namespace detail

inline std::string serialize154(const State154& state) {
  std::string out = "weftforge-dialogue154 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_nodes_per_tree=" +
         std::to_string(state.max_nodes_per_tree);
  out += " max_choices_per_node=" +
         std::to_string(state.max_choices_per_node);
  out += " max_variables=" +
         std::to_string(state.max_variables);
  out += "\n";
  out += "variables count=" +
         std::to_string(state.variables.size()) + "\n";
  for (const Variable154& variable : state.variables) {
    out += "variable id=" + variable.id;
    out += " kind=";
    out += variable_kind_name154(variable.kind);
    out += variable.flag_value ? " flag=1" : " flag=0";
    out += " numeric=" +
           std::to_string(variable.numeric_value);
    out += "\n";
  }
  out += "trees count=" + std::to_string(state.trees.size()) +
         "\n";
  for (const Tree154& tree : state.trees) {
    out += "tree id=" + tree.id;
    out += " title=" + detail::encode_text154(tree.title);
    out += " start=" +
           detail::encode_text154(tree.start_node_id);
    out += " nodes=" + std::to_string(tree.nodes.size());
    out += "\n";
    for (const Node154& node : tree.nodes) {
      out += "node id=" + node.id;
      out += " speaker=" + detail::encode_text154(node.speaker);
      out += " text=" + detail::encode_text154(node.text);
      out += " next=" +
             detail::encode_text154(node.next_node_id);
      out += node.terminal ? " terminal=1" : " terminal=0";
      out += " choices=" +
             std::to_string(node.choices.size());
      out += "\n";
      for (const Choice154& choice : node.choices) {
        out += "choice id=" + choice.id;
        out += " text=" + detail::encode_text154(choice.text);
        out += " target=" +
               detail::encode_text154(choice.target_node_id);
        out += " condition=";
        out += condition_kind_name154(choice.condition.kind);
        out += " ref=" +
               detail::encode_text154(choice.condition.ref_id);
        out += " comparator=";
        out += comparator_name154(choice.condition.comparator);
        out += " threshold=" +
               std::to_string(choice.condition.threshold);
        out += "\n";
      }
    }
  }
  out += "end\n";
  return out;
}

// Strict parse: any defect is a named refusal and
// the target stays byte-identical. Diagnostic
// states (duplicate ids, dangling jumps, trapped
// cycles, unreachable nodes, empty text) round-trip
// as diagnostics.
inline std::string deserialize154(const std::string& text,
                                  State154* target) {
  if (target == nullptr)
    return detail::err154("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines154(text);
  std::size_t at = 0;
  const auto next = [&lines, &at]() -> std::string {
    return at < lines.size() ? lines[at++] : std::string();
  };
  if (next() != "weftforge-dialogue154 1")
    return detail::malformed154("header");
  State154 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields154(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_choices;
    std::string max_variables;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value154(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value154(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value154(fields, 3,
                                "max_nodes_per_tree",
                                &max_nodes) ||
        !detail::field_value154(fields, 4,
                                "max_choices_per_node",
                                &max_choices) ||
        !detail::field_value154(fields, 5, "max_variables",
                                &max_variables))
      return detail::malformed154("settings");
    bool authored_only = false;
    if (!detail::parse_flag154(authored, &authored_only))
      return detail::malformed154("settings_authored_only");
    if (!authored_only)
      return detail::err154("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_154(capacity, &parsed) ||
        parsed > kMaxTrees154)
      return detail::malformed154("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_154(max_nodes, &parsed) ||
        parsed > kMaxNodesPerTree154)
      return detail::malformed154("settings_max_nodes");
    candidate.max_nodes_per_tree =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_154(max_choices, &parsed) ||
        parsed > kMaxChoicesPerNode154)
      return detail::malformed154("settings_max_choices");
    candidate.max_choices_per_node =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_154(max_variables, &parsed) ||
        parsed > kMaxVariables154)
      return detail::malformed154("settings_max_variables");
    candidate.max_variables = static_cast<std::size_t>(parsed);
  }
  std::size_t variable_count = 0;
  {
    const std::string line = next();
    const std::string prefix = "variables count=";
    if (line.compare(0, prefix.size(), prefix) != 0)
      return detail::malformed154("variables_count_line");
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_154(line.substr(prefix.size()),
                               &parsed))
      return detail::malformed154("variables_count_number");
    if (parsed > kMaxVariables154)
      return detail::malformed154("variables_count_range");
    variable_count = static_cast<std::size_t>(parsed);
  }
  for (std::size_t i = 0; i < variable_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields154(next());
    if (fields.size() != 5 || fields[0] != "variable")
      return detail::malformed154("variable_shape");
    Variable154 variable;
    std::string value;
    if (!detail::field_value154(fields, 1, "id", &variable.id))
      return detail::malformed154("variable_id_field");
    if (!detail::field_value154(fields, 2, "kind", &value) ||
        !detail::variable_kind_from154(value, &variable.kind))
      return detail::malformed154("variable_kind");
    if (!detail::field_value154(fields, 3, "flag", &value) ||
        !detail::parse_flag154(value, &variable.flag_value))
      return detail::malformed154("variable_flag");
    if (!detail::field_value154(fields, 4, "numeric",
                                &value) ||
        !detail::parse_i64_154(value, &variable.numeric_value))
      return detail::malformed154("variable_numeric");
    candidate.variables.push_back(variable);
  }
  std::size_t tree_count = 0;
  {
    const std::string line = next();
    const std::string prefix = "trees count=";
    if (line.compare(0, prefix.size(), prefix) != 0)
      return detail::malformed154("trees_count_line");
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_154(line.substr(prefix.size()),
                               &parsed))
      return detail::malformed154("trees_count_number");
    if (parsed > kMaxTrees154)
      return detail::malformed154("trees_count_range");
    tree_count = static_cast<std::size_t>(parsed);
  }
  for (std::size_t i = 0; i < tree_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields154(next());
    if (fields.size() != 5 || fields[0] != "tree")
      return detail::malformed154("tree_shape");
    Tree154 tree;
    std::string value;
    if (!detail::field_value154(fields, 1, "id", &tree.id))
      return detail::malformed154("tree_id_field");
    if (!detail::field_value154(fields, 2, "title", &value) ||
        !detail::decode_text154(value, &tree.title))
      return detail::malformed154("tree_title_escape");
    if (!detail::field_value154(fields, 3, "start", &value) ||
        !detail::decode_text154(value, &tree.start_node_id))
      return detail::malformed154("tree_start_escape");
    std::uint64_t node_count = 0;
    if (!detail::field_value154(fields, 4, "nodes", &value) ||
        !detail::parse_u64_154(value, &node_count) ||
        node_count > kMaxNodesPerTree154)
      return detail::malformed154("tree_nodes_count");
    for (std::uint64_t j = 0; j < node_count; ++j) {
      const std::vector<std::string> node_fields =
          detail::split_fields154(next());
      if (node_fields.size() != 7 || node_fields[0] != "node")
        return detail::malformed154("node_shape");
      Node154 node;
      if (!detail::field_value154(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed154("node_id_field");
      if (!detail::field_value154(node_fields, 2, "speaker",
                                  &value) ||
          !detail::decode_text154(value, &node.speaker))
        return detail::malformed154("node_speaker_escape");
      if (!detail::field_value154(node_fields, 3, "text",
                                  &value) ||
          !detail::decode_text154(value, &node.text))
        return detail::malformed154("node_text_escape");
      if (!detail::field_value154(node_fields, 4, "next",
                                  &value) ||
          !detail::decode_text154(value, &node.next_node_id))
        return detail::malformed154("node_next_escape");
      if (!detail::field_value154(node_fields, 5, "terminal",
                                  &value) ||
          !detail::parse_flag154(value, &node.terminal))
        return detail::malformed154("node_terminal");
      std::uint64_t choice_count = 0;
      if (!detail::field_value154(node_fields, 6, "choices",
                                  &value) ||
          !detail::parse_u64_154(value, &choice_count) ||
          choice_count > kMaxChoicesPerNode154)
        return detail::malformed154("node_choices_count");
      for (std::uint64_t k = 0; k < choice_count; ++k) {
        const std::vector<std::string> choice_fields =
            detail::split_fields154(next());
        if (choice_fields.size() != 8 ||
            choice_fields[0] != "choice")
          return detail::malformed154("choice_shape");
        Choice154 choice;
        if (!detail::field_value154(choice_fields, 1, "id",
                                    &choice.id))
          return detail::malformed154("choice_id_field");
        if (!detail::field_value154(choice_fields, 2, "text",
                                    &value) ||
            !detail::decode_text154(value, &choice.text))
          return detail::malformed154("choice_text_escape");
        if (!detail::field_value154(choice_fields, 3,
                                    "target", &value) ||
            !detail::decode_text154(value,
                                    &choice.target_node_id))
          return detail::malformed154("choice_target_escape");
        if (!detail::field_value154(choice_fields, 4,
                                    "condition", &value) ||
            !detail::condition_kind_from154(
                value, &choice.condition.kind))
          return detail::malformed154("choice_condition");
        if (!detail::field_value154(choice_fields, 5, "ref",
                                    &value) ||
            !detail::decode_text154(value,
                                    &choice.condition.ref_id))
          return detail::malformed154("choice_ref_escape");
        if (!detail::field_value154(choice_fields, 6,
                                    "comparator", &value) ||
            !detail::comparator_from154(
                value, &choice.condition.comparator))
          return detail::malformed154("choice_comparator");
        if (!detail::field_value154(choice_fields, 7,
                                    "threshold", &value) ||
            !detail::parse_i64_154(
                value, &choice.condition.threshold))
          return detail::malformed154("choice_threshold");
        node.choices.push_back(choice);
      }
      tree.nodes.push_back(node);
    }
    candidate.trees.push_back(tree);
  }
  if (next() != "end")
    return detail::malformed154("missing_end");
  if (at != lines.size())
    return detail::malformed154("trailing");
  const std::string error = validate_state154(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity154(
    const Diagnostic154& diagnostic) {
  return std::string(
             diagnostic_kind_name154(diagnostic.kind)) +
         "|" + diagnostic.subject + "|" +
         diagnostic.reference;
}
inline std::string commit154(State154* state,
                             State154 candidate) {
  const std::string error = validate_state154(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic154& diagnostic :
       diagnostics154(*state))
    ++before[diagnostic_identity154(diagnostic)];
  for (const Diagnostic154& diagnostic :
       diagnostics154(candidate)) {
    const std::string identity =
        diagnostic_identity154(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err154("EditCreatesDiagnostic",
                    diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Tree154* mutable_tree154(State154* state,
                                const std::string& id) {
  for (Tree154& tree : state->trees)
    if (tree.id == id) return &tree;
  return nullptr;
}
inline Node154* mutable_node154(Tree154* tree,
                                const std::string& id) {
  for (Node154& node : tree->nodes)
    if (node.id == id) return &node;
  return nullptr;
}
inline Choice154* mutable_choice154(
    Node154* node, const std::string& id) {
  for (Choice154& choice : node->choices)
    if (choice.id == id) return &choice;
  return nullptr;
}
inline Variable154* mutable_variable154(
    State154* state, const std::string& id) {
  for (Variable154& variable : state->variables)
    if (variable.id == id) return &variable;
  return nullptr;
}
inline std::string tree_unknown154(const std::string& id) {
  return err154("TreeUnknown", "tree=" + id);
}
inline std::string node_unknown154(const std::string& tree_id,
                                   const std::string& id) {
  return err154("NodeUnknown",
                "tree=" + tree_id + ":node=" + id);
}
inline std::string choice_unknown154(
    const std::string& tree_id, const std::string& node_id,
    const std::string& id) {
  return err154("ChoiceUnknown", "tree=" + tree_id +
                                     ":node=" + node_id +
                                     ":choice=" + id);
}
}  // namespace detail

inline std::string add_tree154(State154* state,
                               const Tree154& tree) {
  if (state == nullptr)
    return detail::err154("NullTarget", "add_tree");
  State154 candidate = *state;
  candidate.trees.push_back(tree);
  return detail::commit154(state, std::move(candidate));
}

inline std::string remove_tree154(State154* state,
                                  const std::string& id) {
  if (state == nullptr)
    return detail::err154("NullTarget", "remove_tree");
  if (state->find_tree(id) == nullptr)
    return detail::tree_unknown154(id);
  State154 candidate = *state;
  candidate.trees.erase(
      std::remove_if(candidate.trees.begin(),
                     candidate.trees.end(),
                     [&id](const Tree154& tree) {
                       return tree.id == id;
                     }),
      candidate.trees.end());
  return detail::commit154(state, std::move(candidate));
}

inline std::string rename_tree_id154(
    State154* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err154("NullTarget", "rename_tree_id");
  if (state->find_tree(id) == nullptr)
    return detail::tree_unknown154(id);
  State154 candidate = *state;
  for (Tree154& tree : candidate.trees)
    if (tree.id == id) tree.id = new_id;
  return detail::commit154(state, std::move(candidate));
}

inline std::string set_tree_title154(
    State154* state, const std::string& id,
    const std::string& title) {
  if (state == nullptr)
    return detail::err154("NullTarget", "set_tree_title");
  if (state->find_tree(id) == nullptr)
    return detail::tree_unknown154(id);
  State154 candidate = *state;
  detail::mutable_tree154(&candidate, id)->title = title;
  return detail::commit154(state, std::move(candidate));
}

// Setting a start node that does not exist would
// create a MissingStartNode diagnostic and is
// refused by that name.
inline std::string set_start_node154(
    State154* state, const std::string& id,
    const std::string& start_node_id) {
  if (state == nullptr)
    return detail::err154("NullTarget", "set_start_node");
  if (state->find_tree(id) == nullptr)
    return detail::tree_unknown154(id);
  State154 candidate = *state;
  detail::mutable_tree154(&candidate, id)->start_node_id =
      start_node_id;
  return detail::commit154(state, std::move(candidate));
}

inline std::string add_node154(State154* state,
                               const std::string& tree_id,
                               const Node154& node) {
  if (state == nullptr)
    return detail::err154("NullTarget", "add_node");
  if (state->find_tree(tree_id) == nullptr)
    return detail::tree_unknown154(tree_id);
  State154 candidate = *state;
  detail::mutable_tree154(&candidate, tree_id)
      ->nodes.push_back(node);
  return detail::commit154(state, std::move(candidate));
}

// Removing a node that is the start node or a jump
// target would strand references and is refused by
// the diagnostic it would create.
inline std::string remove_node154(State154* state,
                                  const std::string& tree_id,
                                  const std::string& id) {
  if (state == nullptr)
    return detail::err154("NullTarget", "remove_node");
  const Tree154* tree = state->find_tree(tree_id);
  if (tree == nullptr) return detail::tree_unknown154(tree_id);
  if (tree->find_node(id) == nullptr)
    return detail::node_unknown154(tree_id, id);
  State154 candidate = *state;
  Tree154* edited = detail::mutable_tree154(&candidate, tree_id);
  edited->nodes.erase(
      std::remove_if(edited->nodes.begin(), edited->nodes.end(),
                     [&id](const Node154& node) {
                       return node.id == id;
                     }),
      edited->nodes.end());
  return detail::commit154(state, std::move(candidate));
}

// Renaming rewrites the start node, every
// fallthrough jump and every choice target in the
// same transaction; renaming onto an existing id
// would duplicate it and is refused by name.
inline std::string rename_node_id154(
    State154* state, const std::string& tree_id,
    const std::string& id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err154("NullTarget", "rename_node_id");
  const Tree154* tree = state->find_tree(tree_id);
  if (tree == nullptr) return detail::tree_unknown154(tree_id);
  if (tree->find_node(id) == nullptr)
    return detail::node_unknown154(tree_id, id);
  State154 candidate = *state;
  for (Tree154& row : candidate.trees) {
    if (row.id != tree_id) continue;
    if (row.start_node_id == id) row.start_node_id = new_id;
    for (Node154& node : row.nodes) {
      if (node.id == id) node.id = new_id;
      if (node.next_node_id == id)
        node.next_node_id = new_id;
      for (Choice154& choice : node.choices)
        if (choice.target_node_id == id)
          choice.target_node_id = new_id;
    }
  }
  return detail::commit154(state, std::move(candidate));
}

inline std::string set_node_speaker154(
    State154* state, const std::string& tree_id,
    const std::string& id, const std::string& speaker) {
  if (state == nullptr)
    return detail::err154("NullTarget", "set_node_speaker");
  const Tree154* tree = state->find_tree(tree_id);
  if (tree == nullptr) return detail::tree_unknown154(tree_id);
  if (tree->find_node(id) == nullptr)
    return detail::node_unknown154(tree_id, id);
  State154 candidate = *state;
  detail::mutable_node154(
      detail::mutable_tree154(&candidate, tree_id), id)
      ->speaker = speaker;
  return detail::commit154(state, std::move(candidate));
}

inline std::string set_node_text154(
    State154* state, const std::string& tree_id,
    const std::string& id, const std::string& text) {
  if (state == nullptr)
    return detail::err154("NullTarget", "set_node_text");
  const Tree154* tree = state->find_tree(tree_id);
  if (tree == nullptr) return detail::tree_unknown154(tree_id);
  if (tree->find_node(id) == nullptr)
    return detail::node_unknown154(tree_id, id);
  State154 candidate = *state;
  detail::mutable_node154(
      detail::mutable_tree154(&candidate, tree_id), id)
      ->text = text;
  return detail::commit154(state, std::move(candidate));
}

// Marking a branching node terminal, or a terminal
// node non-terminal with no branches, is refused
// by the diagnostic it would create.
inline std::string set_node_terminal154(
    State154* state, const std::string& tree_id,
    const std::string& id, bool terminal) {
  if (state == nullptr)
    return detail::err154("NullTarget", "set_node_terminal");
  const Tree154* tree = state->find_tree(tree_id);
  if (tree == nullptr) return detail::tree_unknown154(tree_id);
  if (tree->find_node(id) == nullptr)
    return detail::node_unknown154(tree_id, id);
  State154 candidate = *state;
  detail::mutable_node154(
      detail::mutable_tree154(&candidate, tree_id), id)
      ->terminal = terminal;
  return detail::commit154(state, std::move(candidate));
}

inline std::string set_node_next154(
    State154* state, const std::string& tree_id,
    const std::string& id, const std::string& next_node_id) {
  if (state == nullptr)
    return detail::err154("NullTarget", "set_node_next");
  const Tree154* tree = state->find_tree(tree_id);
  if (tree == nullptr) return detail::tree_unknown154(tree_id);
  if (tree->find_node(id) == nullptr)
    return detail::node_unknown154(tree_id, id);
  State154 candidate = *state;
  detail::mutable_node154(
      detail::mutable_tree154(&candidate, tree_id), id)
      ->next_node_id = next_node_id;
  return detail::commit154(state, std::move(candidate));
}

// Adding a node alone would strand it unreachable
// and adding a branch alone would dangle it, so a
// new reachable node is authored atomically: the
// node and the choice branch that reaches it land
// in one transaction, refused whole by name if
// either half would create a diagnostic.
inline std::string add_branch_node154(
    State154* state, const std::string& tree_id,
    const std::string& from_node_id, const Choice154& choice,
    const Node154& node) {
  if (state == nullptr)
    return detail::err154("NullTarget", "add_branch_node");
  const Tree154* tree = state->find_tree(tree_id);
  if (tree == nullptr) return detail::tree_unknown154(tree_id);
  if (tree->find_node(from_node_id) == nullptr)
    return detail::node_unknown154(tree_id, from_node_id);
  State154 candidate = *state;
  Tree154* edited = detail::mutable_tree154(&candidate, tree_id);
  edited->nodes.push_back(node);
  detail::mutable_node154(edited, from_node_id)
      ->choices.push_back(choice);
  return detail::commit154(state, std::move(candidate));
}

// The fallthrough twin: a new node reached by
// rewiring one node's fallthrough jump to it, in
// one transaction. Rewiring away from a node only
// reached through that jump strands it and is
// refused by the UnreachableNode name.
inline std::string add_fallthrough_node154(
    State154* state, const std::string& tree_id,
    const std::string& from_node_id, const Node154& node) {
  if (state == nullptr)
    return detail::err154("NullTarget",
                          "add_fallthrough_node");
  const Tree154* tree = state->find_tree(tree_id);
  if (tree == nullptr) return detail::tree_unknown154(tree_id);
  if (tree->find_node(from_node_id) == nullptr)
    return detail::node_unknown154(tree_id, from_node_id);
  State154 candidate = *state;
  Tree154* edited = detail::mutable_tree154(&candidate, tree_id);
  edited->nodes.push_back(node);
  detail::mutable_node154(edited, from_node_id)
      ->next_node_id = node.id;
  return detail::commit154(state, std::move(candidate));
}

inline std::string add_choice154(State154* state,
                                 const std::string& tree_id,
                                 const std::string& node_id,
                                 const Choice154& choice) {
  if (state == nullptr)
    return detail::err154("NullTarget", "add_choice");
  const Tree154* tree = state->find_tree(tree_id);
  if (tree == nullptr) return detail::tree_unknown154(tree_id);
  if (tree->find_node(node_id) == nullptr)
    return detail::node_unknown154(tree_id, node_id);
  State154 candidate = *state;
  detail::mutable_node154(
      detail::mutable_tree154(&candidate, tree_id), node_id)
      ->choices.push_back(choice);
  return detail::commit154(state, std::move(candidate));
}

// Removing the last branch of a non-terminal node
// would dead-end it and is refused by that name.
inline std::string remove_choice154(
    State154* state, const std::string& tree_id,
    const std::string& node_id, const std::string& id) {
  if (state == nullptr)
    return detail::err154("NullTarget", "remove_choice");
  const Tree154* tree = state->find_tree(tree_id);
  if (tree == nullptr) return detail::tree_unknown154(tree_id);
  const Node154* node = tree->find_node(node_id);
  if (node == nullptr)
    return detail::node_unknown154(tree_id, node_id);
  bool known = false;
  for (const Choice154& choice : node->choices)
    if (choice.id == id) known = true;
  if (!known)
    return detail::choice_unknown154(tree_id, node_id, id);
  State154 candidate = *state;
  Node154* edited = detail::mutable_node154(
      detail::mutable_tree154(&candidate, tree_id), node_id);
  edited->choices.erase(
      std::remove_if(edited->choices.begin(),
                     edited->choices.end(),
                     [&id](const Choice154& choice) {
                       return choice.id == id;
                     }),
      edited->choices.end());
  return detail::commit154(state, std::move(candidate));
}

inline std::string set_choice_text154(
    State154* state, const std::string& tree_id,
    const std::string& node_id, const std::string& id,
    const std::string& text) {
  if (state == nullptr)
    return detail::err154("NullTarget", "set_choice_text");
  const Tree154* tree = state->find_tree(tree_id);
  if (tree == nullptr) return detail::tree_unknown154(tree_id);
  const Node154* node = tree->find_node(node_id);
  if (node == nullptr)
    return detail::node_unknown154(tree_id, node_id);
  State154 candidate = *state;
  Choice154* choice = detail::mutable_choice154(
      detail::mutable_node154(
          detail::mutable_tree154(&candidate, tree_id),
          node_id),
      id);
  if (choice == nullptr)
    return detail::choice_unknown154(tree_id, node_id, id);
  choice->text = text;
  return detail::commit154(state, std::move(candidate));
}

inline std::string set_choice_target154(
    State154* state, const std::string& tree_id,
    const std::string& node_id, const std::string& id,
    const std::string& target_node_id) {
  if (state == nullptr)
    return detail::err154("NullTarget", "set_choice_target");
  const Tree154* tree = state->find_tree(tree_id);
  if (tree == nullptr) return detail::tree_unknown154(tree_id);
  const Node154* node = tree->find_node(node_id);
  if (node == nullptr)
    return detail::node_unknown154(tree_id, node_id);
  State154 candidate = *state;
  Choice154* choice = detail::mutable_choice154(
      detail::mutable_node154(
          detail::mutable_tree154(&candidate, tree_id),
          node_id),
      id);
  if (choice == nullptr)
    return detail::choice_unknown154(tree_id, node_id, id);
  choice->target_node_id = target_node_id;
  return detail::commit154(state, std::move(candidate));
}

inline std::string set_choice_condition154(
    State154* state, const std::string& tree_id,
    const std::string& node_id, const std::string& id,
    const Condition154& condition) {
  if (state == nullptr)
    return detail::err154("NullTarget",
                          "set_choice_condition");
  const Tree154* tree = state->find_tree(tree_id);
  if (tree == nullptr) return detail::tree_unknown154(tree_id);
  const Node154* node = tree->find_node(node_id);
  if (node == nullptr)
    return detail::node_unknown154(tree_id, node_id);
  State154 candidate = *state;
  Choice154* choice = detail::mutable_choice154(
      detail::mutable_node154(
          detail::mutable_tree154(&candidate, tree_id),
          node_id),
      id);
  if (choice == nullptr)
    return detail::choice_unknown154(tree_id, node_id, id);
  choice->condition = condition;
  return detail::commit154(state, std::move(candidate));
}

inline std::string add_variable154(
    State154* state, const Variable154& variable) {
  if (state == nullptr)
    return detail::err154("NullTarget", "add_variable");
  State154 candidate = *state;
  candidate.variables.push_back(variable);
  return detail::commit154(state, std::move(candidate));
}

// Removing a variable a condition reads would
// strand that condition and is refused by the
// MissingConditionVariable name.
inline std::string remove_variable154(
    State154* state, const std::string& id) {
  if (state == nullptr)
    return detail::err154("NullTarget", "remove_variable");
  if (state->find_variable(id) == nullptr)
    return detail::err154("VariableUnknown",
                          "variable=" + id);
  State154 candidate = *state;
  candidate.variables.erase(
      std::remove_if(candidate.variables.begin(),
                     candidate.variables.end(),
                     [&id](const Variable154& variable) {
                       return variable.id == id;
                     }),
      candidate.variables.end());
  return detail::commit154(state, std::move(candidate));
}

// Renaming rewrites every condition reference in
// the same transaction.
inline std::string rename_variable_id154(
    State154* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err154("NullTarget",
                          "rename_variable_id");
  if (state->find_variable(id) == nullptr)
    return detail::err154("VariableUnknown",
                          "variable=" + id);
  State154 candidate = *state;
  for (Variable154& variable : candidate.variables)
    if (variable.id == id) variable.id = new_id;
  for (Tree154& tree : candidate.trees)
    for (Node154& node : tree.nodes)
      for (Choice154& choice : node.choices)
        if (choice.condition.ref_id == id)
          choice.condition.ref_id = new_id;
  return detail::commit154(state, std::move(candidate));
}

inline std::string set_variable_value154(
    State154* state, const std::string& id, bool flag_value,
    std::int64_t numeric_value) {
  if (state == nullptr)
    return detail::err154("NullTarget",
                          "set_variable_value");
  if (state->find_variable(id) == nullptr)
    return detail::err154("VariableUnknown",
                          "variable=" + id);
  State154 candidate = *state;
  Variable154* variable =
      detail::mutable_variable154(&candidate, id);
  variable->flag_value = flag_value;
  variable->numeric_value = numeric_value;
  return detail::commit154(state, std::move(candidate));
}

inline std::string set_capacity154(State154* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err154("NullTarget", "set_capacity");
  State154 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit154(state, std::move(candidate));
}

inline std::string set_limits154(
    State154* state, std::size_t max_nodes_per_tree,
    std::size_t max_choices_per_node,
    std::size_t max_variables) {
  if (state == nullptr)
    return detail::err154("NullTarget", "set_limits");
  State154 candidate = *state;
  candidate.max_nodes_per_tree = max_nodes_per_tree;
  candidate.max_choices_per_node = max_choices_per_node;
  candidate.max_variables = max_variables;
  return detail::commit154(state, std::move(candidate));
}

inline std::string load_demo154(State154* state) {
  if (state == nullptr)
    return detail::err154("NullTarget", "load_demo");
  State154 candidate = make_demo_state154();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear154(State154* state) {
  if (state == nullptr)
    return detail::err154("NullTarget", "clear");
  State154 candidate;
  candidate.capacity = state->capacity;
  candidate.max_nodes_per_tree = state->max_nodes_per_tree;
  candidate.max_choices_per_node =
      state->max_choices_per_node;
  candidate.max_variables = state->max_variables;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

// Heal the first diagnostic, one at a time. The
// heal must strictly reduce the diagnostic count
// or it is refused byte-identical. Placeholder
// nodes, branches, variables and text are authored
// and disclosed through the healed line. Compound
// heals disclose every part: a trapped cycle gains
// a placeholder exit branch to a terminal node
// (created disclosed when the tree has none) so
// no member is stranded unreachable, a missing
// start gains placeholder branches to nodes it
// would otherwise strand, and removing a branch
// or an unreachable node never leaves a dead end
// or a dangling incoming jump behind.
inline std::string heal_first154(State154* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err154("NullTarget", "heal_first");
  const std::vector<Diagnostic154> diagnostics =
      diagnostics154(*state);
  if (diagnostics.empty())
    return detail::err154("NoDiagnostic", "heal_first");
  const Diagnostic154 first = diagnostics.front();
  State154 candidate = *state;
  std::string action;
  const auto tree_at = [&candidate,
                        &first]() -> Tree154* {
    if (first.index >= candidate.trees.size())
      return nullptr;
    return &candidate.trees[first.index];
  };
  const auto node_at = [&tree_at, &first]() -> Node154* {
    Tree154* tree = tree_at();
    if (tree == nullptr ||
        first.sub_index >= tree->nodes.size())
      return nullptr;
    return &tree->nodes[first.sub_index];
  };
  const auto choice_at = [&node_at, &first]() -> Choice154* {
    Node154* node = node_at();
    if (node == nullptr ||
        first.choice_index >= node->choices.size())
      return nullptr;
    return &node->choices[first.choice_index];
  };
  const auto guard_dead_end = [](Node154* node) -> bool {
    if (!node->terminal && node->choices.empty() &&
        node->next_node_id.empty()) {
      node->terminal = true;
      return true;
    }
    return false;
  };
  const auto unique_node_id = [](const Tree154& tree,
                                 const std::string& stem) {
    std::string id = stem;
    for (int n = 2; tree.find_node(id) != nullptr; ++n)
      id = stem + "_" + std::to_string(n);
    return id;
  };
  const auto unique_choice_id = [](const Node154& node,
                                   const std::string& stem) {
    std::string id = stem;
    for (int n = 2;; ++n) {
      bool taken = false;
      for (const Choice154& choice : node.choices)
        if (choice.id == id) taken = true;
      if (!taken) return id;
      id = stem + "_" + std::to_string(n);
    }
  };
  const auto unique_variable_id =
      [&candidate](const std::string& stem) {
        std::string id = stem;
        for (int n = 2;
             candidate.find_variable(id) != nullptr; ++n)
          id = stem + "_" + std::to_string(n);
        return id;
      };
  // Add a disclosed placeholder branch, raising the
  // authored choice limit when the branch needs the
  // room. Returns false only at the hard cap.
  const auto add_placeholder_branch =
      [&candidate, &unique_choice_id](
          Node154* node, const std::string& target,
          const std::string& text) -> bool {
    if (node->choices.size() >= kMaxChoicesPerNode154)
      return false;
    if (node->terminal) node->terminal = false;
    node->choices.push_back(make_choice154(
        unique_choice_id(*node, "placeholder_branch"), text,
        target,
        make_condition154(ConditionKind154::Always, "",
                          Comparator154::Equal, 0)));
    if (node->choices.size() > candidate.max_choices_per_node)
      candidate.max_choices_per_node = node->choices.size();
    return true;
  };
  // Remove nodes plus every incoming jump to them,
  // guarding predecessors against a new dead end.
  const auto remove_nodes_compound =
      [&guard_dead_end](Tree154* tree,
                        const std::set<std::string>& ids) {
        tree->nodes.erase(
            std::remove_if(
                tree->nodes.begin(), tree->nodes.end(),
                [&ids](const Node154& node) {
                  return ids.count(node.id) != 0;
                }),
            tree->nodes.end());
        for (Node154& node : tree->nodes) {
          if (ids.count(node.next_node_id) != 0)
            node.next_node_id.clear();
          node.choices.erase(
              std::remove_if(
                  node.choices.begin(), node.choices.end(),
                  [&ids](const Choice154& choice) {
                    return ids.count(choice.target_node_id) !=
                           0;
                  }),
              node.choices.end());
          guard_dead_end(&node);
        }
      };

  switch (first.kind) {
    case DiagnosticKind154::DuplicateTreeId: {
      bool kept = false;
      std::vector<Tree154> kept_trees;
      for (const Tree154& tree : candidate.trees) {
        if (tree.id == first.subject) {
          if (kept) continue;
          kept = true;
        }
        kept_trees.push_back(tree);
      }
      candidate.trees = std::move(kept_trees);
      action = "dropped duplicate tree row";
      break;
    }
    case DiagnosticKind154::DuplicateNodeId: {
      Tree154* tree = tree_at();
      if (tree == nullptr ||
          first.sub_index >= tree->nodes.size())
        return detail::err154("HealTargetMissing",
                              first.detail);
      tree->nodes.erase(tree->nodes.begin() +
                        static_cast<std::ptrdiff_t>(
                            first.sub_index));
      action = "dropped duplicate node row (first row kept)";
      break;
    }
    case DiagnosticKind154::DuplicateChoiceId: {
      Node154* node = node_at();
      Choice154* choice = choice_at();
      if (node == nullptr || choice == nullptr)
        return detail::err154("HealTargetMissing",
                              first.detail);
      choice->id = unique_choice_id(*node, choice->id);
      action = "later choice renamed with a suffix";
      break;
    }
    case DiagnosticKind154::DuplicateVariableId: {
      bool kept = false;
      std::vector<Variable154> kept_variables;
      for (const Variable154& variable : candidate.variables) {
        if (variable.id == first.reference) {
          if (kept) continue;
          kept = true;
        }
        kept_variables.push_back(variable);
      }
      candidate.variables = std::move(kept_variables);
      action = "dropped duplicate variable row";
      break;
    }
    case DiagnosticKind154::EmptyTree: {
      Tree154* tree = tree_at();
      if (tree == nullptr)
        return detail::err154("HealTargetMissing",
                              first.detail);
      Node154 placeholder = make_node154(
          "placeholder_node", "Narrator",
          "Authored placeholder line.", "", true);
      tree->start_node_id = placeholder.id;
      tree->nodes.push_back(placeholder);
      if (tree->nodes.size() > candidate.max_nodes_per_tree)
        candidate.max_nodes_per_tree = tree->nodes.size();
      action =
          "authored disclosed placeholder terminal node "
          "as the start node";
      break;
    }
    case DiagnosticKind154::MissingStartNode: {
      Tree154* tree = tree_at();
      if (tree == nullptr || tree->nodes.empty())
        return detail::err154("HealTargetMissing",
                              first.detail);
      tree->start_node_id = tree->nodes.front().id;
      const std::set<std::string> reached =
          detail::reachable_from154(*tree,
                                    tree->start_node_id);
      std::vector<std::string> stranded;
      for (const std::string& id :
           detail::distinct_node_ids154(*tree))
        if (reached.count(id) == 0) stranded.push_back(id);
      std::size_t connected = 0;
      Node154* start_node =
          detail::mutable_node154(tree, tree->start_node_id);
      for (const std::string& id : stranded) {
        if (add_placeholder_branch(
                start_node, id,
                "Authored placeholder branch")) {
          ++connected;
        } else {
          std::set<std::string> drop;
          drop.insert(id);
          remove_nodes_compound(tree, drop);
        }
      }
      action =
          "start node set to the first authored node";
      if (connected > 0)
        action +=
            " with disclosed placeholder branches to " +
            std::to_string(connected) +
            " node(s) it would otherwise strand";
      if (connected < stranded.size())
        action +=
            "; remaining stranded nodes removed with "
            "their incoming jumps (disclosed)";
      break;
    }
    case DiagnosticKind154::DanglingJump: {
      Node154* node = node_at();
      if (node == nullptr)
        return detail::err154("HealTargetMissing",
                              first.detail);
      if (first.reference.find(":next:") !=
          std::string::npos) {
        node->next_node_id.clear();
        action =
            "dangling fallthrough jump cleared "
            "(disclosed; no node invented)";
      } else {
        if (first.choice_index >= node->choices.size())
          return detail::err154("HealTargetMissing",
                                first.detail);
        node->choices.erase(
            node->choices.begin() +
            static_cast<std::ptrdiff_t>(first.choice_index));
        action =
            "dangling branch removed (disclosed; no "
            "node invented)";
      }
      if (guard_dead_end(node))
        action +=
            "; node marked terminal so it is not a "
            "dead end (disclosed)";
      break;
    }
    case DiagnosticKind154::TrappedCycle: {
      Tree154* tree = tree_at();
      if (tree == nullptr)
        return detail::err154("HealTargetMissing",
                              first.detail);
      std::vector<std::string> group;
      std::size_t begin = 0;
      while (begin <= first.reference.size()) {
        const std::size_t comma =
            first.reference.find(',', begin);
        if (comma == std::string::npos) {
          group.push_back(first.reference.substr(begin));
          break;
        }
        group.push_back(
            first.reference.substr(begin, comma - begin));
        begin = comma + 1;
      }
      const std::set<std::string> members(group.begin(),
                                          group.end());
      // Prefer a terminal the start node can already
      // reach, so the exit branch does not silently
      // adopt an unreachable node as its target.
      const std::set<std::string> reached_from_start =
          (!tree->start_node_id.empty() &&
           tree->find_node(tree->start_node_id) != nullptr)
              ? detail::reachable_from154(
                    *tree, tree->start_node_id)
              : std::set<std::string>();
      std::string exit_target;
      for (const Node154& node : tree->nodes) {
        if (node.terminal && members.count(node.id) == 0 &&
            reached_from_start.count(node.id) != 0) {
          exit_target = node.id;
          break;
        }
      }
      if (exit_target.empty()) {
        for (const Node154& node : tree->nodes) {
          if (node.terminal && members.count(node.id) == 0) {
            exit_target = node.id;
            break;
          }
        }
      }
      bool created_exit = false;
      if (exit_target.empty()) {
        Node154 placeholder = make_node154(
            unique_node_id(*tree, "placeholder_exit"),
            "Narrator", "Authored placeholder exit line.",
            "", true);
        exit_target = placeholder.id;
        tree->nodes.push_back(placeholder);
        if (tree->nodes.size() > candidate.max_nodes_per_tree)
          candidate.max_nodes_per_tree = tree->nodes.size();
        created_exit = true;
      }
      Node154* member =
          detail::mutable_node154(tree, group.front());
      if (member == nullptr ||
          !add_placeholder_branch(
              member, exit_target,
              "Leave (authored placeholder exit)"))
        return detail::err154("HealTargetMissing",
                              first.detail);
      action =
          "disclosed placeholder exit branch added from " +
          group.front() + " to terminal " + exit_target;
      if (created_exit)
        action += " (exit node authored disclosed)";
      const bool start_known =
          !tree->start_node_id.empty() &&
          tree->find_node(tree->start_node_id) != nullptr;
      if (start_known &&
          detail::reachable_from154(*tree,
                                    tree->start_node_id)
                  .count(group.front()) == 0) {
        Node154* start_node = detail::mutable_node154(
            tree, tree->start_node_id);
        if (add_placeholder_branch(
                start_node, group.front(),
                "Authored placeholder branch"))
          action +=
              "; disclosed placeholder branch from the "
              "start node so the cycle stays reachable";
      }
      break;
    }
    case DiagnosticKind154::UnreachableNode: {
      Tree154* tree = tree_at();
      if (tree == nullptr)
        return detail::err154("HealTargetMissing",
                              first.detail);
      std::set<std::string> drop;
      drop.insert(first.reference);
      remove_nodes_compound(tree, drop);
      action =
          "unreachable node removed with its incoming "
          "jumps (disclosed; no branch invented)";
      break;
    }
    case DiagnosticKind154::EmptyTreeTitle: {
      Tree154* tree = tree_at();
      if (tree == nullptr)
        return detail::err154("HealTargetMissing",
                              first.detail);
      tree->title = tree->id;
      action = "authored placeholder title from tree id";
      break;
    }
    case DiagnosticKind154::EmptySpeaker: {
      Node154* node = node_at();
      if (node == nullptr)
        return detail::err154("HealTargetMissing",
                              first.detail);
      node->speaker = "Narrator";
      action = "authored disclosed placeholder speaker";
      break;
    }
    case DiagnosticKind154::EmptyNodeText: {
      Node154* node = node_at();
      if (node == nullptr)
        return detail::err154("HealTargetMissing",
                              first.detail);
      node->text = "Authored placeholder line.";
      action = "authored disclosed placeholder node text";
      break;
    }
    case DiagnosticKind154::EmptyChoiceText: {
      Choice154* choice = choice_at();
      if (choice == nullptr)
        return detail::err154("HealTargetMissing",
                              first.detail);
      choice->text = "Continue";
      action = "authored disclosed placeholder choice text";
      break;
    }
    case DiagnosticKind154::DeadEndNode: {
      Node154* node = node_at();
      if (node == nullptr)
        return detail::err154("HealTargetMissing",
                              first.detail);
      node->terminal = true;
      action = "node marked terminal (disclosed)";
      break;
    }
    case DiagnosticKind154::TerminalWithBranches: {
      Node154* node = node_at();
      if (node == nullptr)
        return detail::err154("HealTargetMissing",
                              first.detail);
      node->terminal = false;
      action =
          "terminal flag cleared, authored branches "
          "kept (disclosed)";
      break;
    }
    case DiagnosticKind154::DuplicateBranch: {
      Node154* node = node_at();
      if (node == nullptr ||
          first.choice_index >= node->choices.size())
        return detail::err154("HealTargetMissing",
                              first.detail);
      node->choices.erase(
          node->choices.begin() +
          static_cast<std::ptrdiff_t>(first.choice_index));
      action = "duplicate branch removed";
      if (guard_dead_end(node))
        action +=
            "; node marked terminal so it is not a "
            "dead end (disclosed)";
      break;
    }
    case DiagnosticKind154::MissingConditionRef:
    case DiagnosticKind154::MissingConditionVariable: {
      Choice154* choice = choice_at();
      if (choice == nullptr)
        return detail::err154("HealTargetMissing",
                              first.detail);
      VariableKind154 wanted = VariableKind154::Flag;
      detail::condition_variable_kind154(
          choice->condition.kind, &wanted);
      if (candidate.variables.size() >= kMaxVariables154) {
        choice->condition = make_condition154(
            ConditionKind154::Always, "",
            Comparator154::Equal, 0);
        action =
            "snapshot at the hard cap, so the condition "
            "was relaxed to always (disclosed)";
        break;
      }
      std::string variable_id = choice->condition.ref_id;
      if (variable_id.empty() ||
          candidate.find_variable(variable_id) != nullptr)
        variable_id =
            unique_variable_id("placeholder_variable");
      Variable154 variable;
      variable.id = variable_id;
      variable.kind = wanted;
      candidate.variables.push_back(variable);
      if (candidate.variables.size() > candidate.max_variables)
        candidate.max_variables = candidate.variables.size();
      choice->condition.ref_id = variable_id;
      action =
          "authored disclosed placeholder snapshot "
          "variable " +
          variable_id + " (" +
          variable_kind_name154(wanted) +
          ", default value)";
      break;
    }
    case DiagnosticKind154::InvalidCondition: {
      Choice154* choice = choice_at();
      if (choice == nullptr)
        return detail::err154("HealTargetMissing",
                              first.detail);
      Condition154& condition = choice->condition;
      if (condition.kind == ConditionKind154::Always)
        condition.ref_id.clear();
      if (condition.kind == ConditionKind154::Numeric) {
        condition.threshold = std::clamp<std::int64_t>(
            condition.threshold, -kMaxThreshold154,
            kMaxThreshold154);
      } else {
        condition.comparator = Comparator154::Equal;
        condition.threshold = 0;
      }
      action = "condition shape normalized (disclosed)";
      // Normalizing can make this branch identical
      // to an earlier one (an always branch that
      // carried a stray reference); drop the
      // normalized duplicate instead of trading one
      // diagnostic for another.
      {
        Node154* node = node_at();
        if (node != nullptr) {
          const std::string signature =
              detail::condition_signature154(*choice);
          bool duplicate = false;
          for (std::size_t k = 0;
               k < first.choice_index &&
               k < node->choices.size();
               ++k)
            if (detail::condition_signature154(
                    node->choices[k]) == signature)
              duplicate = true;
          if (duplicate) {
            node->choices.erase(
                node->choices.begin() +
                static_cast<std::ptrdiff_t>(
                    first.choice_index));
            action +=
                "; normalized branch duplicated an "
                "earlier branch and was removed "
                "(disclosed)";
            if (guard_dead_end(node))
              action +=
                  "; node marked terminal so it is not "
                  "a dead end (disclosed)";
          }
        }
      }
      break;
    }
    case DiagnosticKind154::CapacityExceeded: {
      if (first.subject == "table") {
        candidate.capacity = candidate.trees.size();
        action =
            "capacity raised to the authored tree count";
      } else if (first.subject == "variables") {
        candidate.max_variables = candidate.variables.size();
        action =
            "variable limit raised to the authored count";
      } else if (first.reference == "nodes") {
        Tree154* tree = tree_at();
        if (tree == nullptr)
          return detail::err154("HealTargetMissing",
                                first.detail);
        candidate.max_nodes_per_tree = tree->nodes.size();
        action =
            "node limit raised to the authored count";
      } else {
        Node154* node = node_at();
        if (node == nullptr)
          return detail::err154("HealTargetMissing",
                                first.detail);
        candidate.max_choices_per_node = node->choices.size();
        action =
            "choice limit raised to the authored count";
      }
      break;
    }
  }
  const std::string error = validate_state154(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count154(candidate) >= diagnostics.size())
    return detail::err154("HealDoesNotReduce",
                          first.detail);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name154(
                  first.kind)) +
              " tree=" + first.subject + ": " + action;
  return "";
}

// ---- Honest-gap claims -----------------------------
inline std::string claim_dialogue_runtime154() {
  return detail::err154(
      "DialogueRuntimeNotDone",
      "authored_data_only:no_conversation_played:no_"
      "branch_walked_at_runtime:no_world_touched");
}
inline std::string claim_persistence154() {
  return detail::err154(
      "PersistenceNotDone",
      "serialize154=canonical_in_memory_text:not_a_saved_"
      "format");
}
inline std::string claim_real_window154() {
  return detail::err154(
      "RealWindowNotVerified",
      "headless_imgui_only:real_click=NOT_VERIFIED:gpu="
      "NOT_VERIFIED");
}

inline std::string describe154(const State154& state) {
  const Summary154 summary = summary154(state);
  std::string out = "dialogue154";
  out += " trees=" + std::to_string(summary.tree_count);
  out += " distinct=" +
         std::to_string(summary.distinct_tree_count);
  out += " nodes=" + std::to_string(summary.node_count);
  out += " reachable=" +
         std::to_string(summary.reachable_count);
  out += " unreachable=" +
         std::to_string(summary.unreachable_count);
  out += " terminals=" +
         std::to_string(summary.terminal_count);
  out += " choices=" + std::to_string(summary.choice_count);
  out += " available=" +
         std::to_string(summary.available_count);
  out += " unavailable=" +
         std::to_string(summary.unavailable_count);
  out += " withheld=" +
         std::to_string(summary.withheld_count);
  out += " variables=" +
         std::to_string(summary.variable_count);
  out += " diagnostics=" +
         std::to_string(summary.diagnostic_count);
  out += " summary=" + summary.status;
  out += " capacity=" + std::to_string(state.capacity);
  out += " authored_only=";
  out += state.authored_only ? "true" : "false";
  out += " registry=68 i18n=114 cjk_merge=359";
  out += " dialogue_runtime=NOT_DONE";
  out += " persistence=NOT_DONE";
  out += " real_window=NOT_VERIFIED";
  out += " real_click=NOT_VERIFIED";
  out += " gpu=NOT_VERIFIED";
  return out;
}

// ---- Section render --------------------------------
struct Probe154 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t tree_count = 0;
  std::size_t node_count = 0;
  std::size_t reachable_count = 0;
  std::size_t unreachable_count = 0;
  std::size_t available_count = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  Summary154 summary;
  std::vector<NodeRow154> node_rows;
  std::vector<Diagnostic154> diagnostics;
};

struct SectionResult154 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t node_rows_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t branch_bars_shown = 0;
};

namespace detail {
inline void apply_edit154(State154* state,
                          const std::string& error,
                          const std::string& status) {
  state->last_error = error;
  if (error.empty()) state->last_status = status;
}
inline void status_text154(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "%s", status.c_str());
  } else {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", status.c_str());
    ImGui::PopStyleColor();
  }
}
inline std::string unique_tree_id154(const State154& state,
                                     const std::string& stem) {
  for (int n = 1;; ++n) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s_%02d", stem.c_str(),
                  n);
    if (state.find_tree(buf) == nullptr) return buf;
  }
}
}  // namespace detail

inline SectionResult154 render_section154(
    State154* state, Probe154* probe = nullptr) {
  SectionResult154 result;
  Probe154 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe154();
  if (state == nullptr) {
    result.error =
        detail::err154("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Dialogue tree / branches (154)";

  ImGui::Separator();
  ImGui::TextUnformatted("Dialogue tree / branches (154)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Quest / Dialogue; authored_only, "
      "static availability, dialogue runtime "
      "NOT_DONE, real window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##154"))
    detail::apply_edit154(
        state, load_demo154(state),
        "loaded authored demo (3 tree rows, 2 distinct, "
        "5 named diagnostics; authored data only, no "
        "conversation is played)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##154"))
    detail::apply_edit154(state, clear154(state),
                          "cleared to no dialogue trees");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##154")) {
    std::string healed;
    const std::string error = heal_first154(state, &healed);
    detail::apply_edit154(
        state, error,
        "healed " + healed +
            " (placeholders are disclosed)");
  }
  if (ImGui::SmallButton("Add Dialogue Tree##154")) {
    const std::string id =
        detail::unique_tree_id154(*state, "dialogue");
    Tree154 tree = make_tree154(id, id, "start");
    tree.nodes.push_back(make_node154(
        "start", "Narrator", "Authored opening line.", "",
        true));
    detail::apply_edit154(state, add_tree154(state, tree),
                          "added dialogue tree " + id);
  }

  const std::vector<NodeRow154> node_rows =
      node_rows154(*state);
  const std::vector<Diagnostic154> diagnostics =
      diagnostics154(*state);
  const Summary154 summary = summary154(*state);
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->tree_count = summary.tree_count;
  probe->node_count = summary.node_count;
  probe->reachable_count = summary.reachable_count;
  probe->unreachable_count = summary.unreachable_count;
  probe->available_count = summary.available_count;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu trees (%zu distinct, %zu nodes, %zu "
      "reachable, %zu unreachable, %zu terminals, %zu "
      "choices: %zu available, %zu unavailable, %zu "
      "withheld, %zu snapshot variables), capacity "
      "%zu, %zu diagnostics (%zu graph, %zu "
      "condition, %zu text), summary %s",
      summary.tree_count, summary.distinct_tree_count,
      summary.node_count, summary.reachable_count,
      summary.unreachable_count, summary.terminal_count,
      summary.choice_count, summary.available_count,
      summary.unavailable_count, summary.withheld_count,
      summary.variable_count, state->capacity,
      summary.diagnostic_count, summary.graph_count,
      summary.condition_count, summary.text_count,
      summary.status.c_str());
  ImGui::PopStyleColor();

  // Branch bars: one per node row; the fill is the
  // statically available share of its choices.
  // Unreachable and withheld rows are grey and
  // named, never shown as a share.
  if (!node_rows.empty()) {
    const float label_w = 360.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(node_rows.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##dialogue154_branches", ImVec2(0.0f, canvas_h),
            true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float bar_x = origin.x + label_w;
      const float bar_w = std::max(
          80.0f, ImGui::GetContentRegionAvail().x - label_w -
                     330.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "tree / node (speaker)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "available branch share");
      for (std::size_t i = 0; i < node_rows.size(); ++i) {
        const NodeRow154& row = node_rows[i];
        const float y =
            origin.y + 26.0f +
            strip_h * static_cast<float>(i);
        const bool grey =
            !row.reachable || row.withheld_count > 0;
        char label[320];
        std::snprintf(
            label, sizeof(label), "%s/%s%s%s (%s)",
            row.tree_id.c_str(), row.node_id.c_str(),
            row.start ? " [start]" : "",
            row.terminal ? " [terminal]" : "",
            row.speaker.empty() ? "(empty speaker)"
                                : row.speaker.c_str());
        draw->AddText(
            ImVec2(origin.x + 4.0f, y + 7.0f),
            IM_COL32(215, 218, 226, 255), label);
        const ImVec2 bar_min(bar_x, y + 4.0f);
        const ImVec2 bar_max(bar_x + bar_w,
                             y + strip_h - 6.0f);
        draw->AddRectFilled(bar_min, bar_max,
                            IM_COL32(42, 45, 56, 255));
        if (!grey && row.choice_count > 0) {
          const float fraction =
              static_cast<float>(row.available_count) /
              static_cast<float>(row.choice_count);
          const ImU32 colour =
              fraction >= 0.999f
                  ? IM_COL32(90, 200, 110, 255)
                  : fraction >= 0.5f
                        ? IM_COL32(110, 190, 240, 255)
                        : IM_COL32(240, 200, 90, 255);
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * fraction, bar_max.y),
              colour);
        }
        draw->AddRect(bar_min, bar_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0,
                      1.0f);
        std::string note_text;
        if (!row.reachable) {
          note_text = "unreachable: " + row.status;
        } else if (row.withheld_count > 0) {
          note_text = "withheld: " + row.status;
        } else if (row.terminal) {
          note_text = "terminal, reachable";
        } else {
          note_text =
              std::to_string(row.available_count) + "/" +
              std::to_string(row.choice_count) +
              " branches available";
          if (!row.next_node_id.empty())
            note_text += ", next " + row.next_node_id;
        }
        char note[320];
        std::snprintf(note, sizeof(note), "%s",
                      note_text.c_str());
        draw->AddText(ImVec2(bar_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.branch_bars_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Branch bars: static availability against the "
        "authored snapshot only; unreachable and "
        "withheld nodes are grey and named, no "
        "conversation is played.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic154& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
    }
  }

  if (node_rows.empty()) {
    ImGui::TextDisabled(
        "No dialogue trees yet; load the authored "
        "demo above (none is invented)");
  } else if (ImGui::BeginTable(
                 "##dialogue154_nodes", 8,
                 ImGuiTableFlags_Borders |
                     ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn(
        "Tree", ImGuiTableColumnFlags_WidthFixed, 150.0f);
    ImGui::TableSetupColumn(
        "Node", ImGuiTableColumnFlags_WidthFixed, 150.0f);
    ImGui::TableSetupColumn(
        "Speaker", ImGuiTableColumnFlags_WidthFixed, 110.0f);
    ImGui::TableSetupColumn(
        "Reachable", ImGuiTableColumnFlags_WidthFixed,
        90.0f);
    ImGui::TableSetupColumn(
        "Terminal", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Choices", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Available", ImGuiTableColumnFlags_WidthFixed,
        110.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const NodeRow154& row : node_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.tree_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.node_id.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::TextUnformatted(
          row.speaker.empty() ? "(empty)"
                              : row.speaker.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::TextUnformatted(row.reachable ? "yes" : "no");
      ImGui::TableSetColumnIndex(4);
      ImGui::TextUnformatted(row.terminal ? "yes" : "no");
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu", row.choice_count);
      ImGui::TableSetColumnIndex(6);
      ImGui::Text("%zu/%zu", row.available_count,
                  row.choice_count);
      ImGui::TableSetColumnIndex(7);
      detail::status_text154(row.status);
      ++result.node_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!state->last_error.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.45f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", state->last_error.c_str());
    ImGui::PopStyleColor();
  } else if (!state->last_status.empty()) {
    ImGui::TextDisabled("%s", state->last_status.c_str());
  }
  probe->footer = describe154(*state);
  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::dialogue154
