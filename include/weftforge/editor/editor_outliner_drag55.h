#pragma once

// Shuttleforge editor step 5 (fifty-fifth cut, 2026-12-26):
// Outliner drag-reorder, data layer. A drag state machine
// (idle -> dragging -> drop/cancel) over the shell
// OutlinerNode list (id/parent; sibling order is list
// order among same-parent nodes), drop-target legality
// with named refusals -- a node can never be dropped on
// itself or into its own subtree, locked nodes cannot be
// dragged and a locked parent cannot receive children --
// and a MoveDescriptor describing the exact parent/order
// change a drop would make, applied by apply_move()
// against the live list with stale-descriptor refusal.
// Single-node drag only; multi-select drag is not claimed.
// Header-only; real-window drag input NOT_VERIFIED.

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "weftforge/editor/editor_shell.h"

namespace wf::editor::drag55 {

inline constexpr bool kRealWindowVerified = false;

using shell::OutlinerNode;

enum class DropPosition { Before, After, Inside };
inline const char* drop_position_name(DropPosition p) {
  switch (p) {
    case DropPosition::Before: return "before";
    case DropPosition::After: return "after";
    case DropPosition::Inside: return "inside";
  }
  return "?";
}

// "" when the node list is a well-formed forest: ids
// unique and non-zero, parents exist (0 = root), no
// self-parent, no cycle.
inline std::string validate_tree(
    const std::vector<OutlinerNode>& nodes) {
  std::map<std::uint64_t, const OutlinerNode*> by_id;
  for (const OutlinerNode& n : nodes) {
    if (n.id == 0) return "OutlinerNodeIdZero:name=" + n.name;
    if (!by_id.emplace(n.id, &n).second)
      return "OutlinerDuplicateNodeId:id=" +
             std::to_string(n.id);
  }
  for (const OutlinerNode& n : nodes) {
    if (n.parent == n.id)
      return "OutlinerSelfParent:id=" + std::to_string(n.id);
    if (n.parent != 0 && by_id.count(n.parent) == 0)
      return "OutlinerParentMissing:id=" +
             std::to_string(n.id) +
             ":parent=" + std::to_string(n.parent);
  }
  for (const OutlinerNode& n : nodes) {
    std::set<std::uint64_t> seen;
    std::uint64_t cur = n.id;
    while (cur != 0) {
      if (!seen.insert(cur).second)
        return "OutlinerCycle:id=" + std::to_string(n.id);
      cur = by_id[cur]->parent;
    }
  }
  return "";
}

inline const OutlinerNode* find_node(
    const std::vector<OutlinerNode>& nodes, std::uint64_t id) {
  for (const OutlinerNode& n : nodes)
    if (n.id == id) return &n;
  return nullptr;
}

// Sibling ids of `parent` in list order.
inline std::vector<std::uint64_t> sibling_ids(
    const std::vector<OutlinerNode>& nodes,
    std::uint64_t parent) {
  std::vector<std::uint64_t> out;
  for (const OutlinerNode& n : nodes)
    if (n.parent == parent) out.push_back(n.id);
  return out;
}

// True when `id` is in the subtree rooted at `ancestor`
// (strict descendant; id == ancestor is not included).
// Assumes a validated tree.
inline bool is_descendant(
    const std::vector<OutlinerNode>& nodes, std::uint64_t id,
    std::uint64_t ancestor) {
  const OutlinerNode* cur = find_node(nodes, id);
  std::set<std::uint64_t> seen;
  while (cur != nullptr && cur->parent != 0) {
    if (cur->parent == ancestor) return true;
    if (!seen.insert(cur->id).second) return false;
    cur = find_node(nodes, cur->parent);
  }
  return false;
}

// Exact description of one reorder/reparent. Indices are
// positions among siblings; new_index is the dragged
// node's final sibling index after the move.
struct MoveDescriptor {
  std::uint64_t dragged_id = 0;
  std::uint64_t target_id = 0;
  DropPosition position = DropPosition::After;
  std::uint64_t old_parent = 0;
  std::uint64_t new_parent = 0;
  std::size_t old_index = 0;
  std::size_t new_index = 0;
  bool parent_changed = false;
  bool order_changed = false;
  bool noop = false;
  // Tree revision the descriptor was computed against;
  // 0 = caller did not track revisions (unchecked).
  std::uint64_t tree_revision = 0;
};

struct MovePlan {
  std::string error;  // "" when the drop is legal
  MoveDescriptor move;
  bool ok() const { return error.empty(); }
};

// Legality + descriptor for dropping `dragged_id`
// before/after/inside `target_id`. Pure: does not mutate.
inline MovePlan plan_move(const std::vector<OutlinerNode>& nodes,
                          std::uint64_t dragged_id,
                          std::uint64_t target_id,
                          DropPosition position,
                          std::uint64_t tree_revision = 0) {
  MovePlan out;
  out.error = validate_tree(nodes);
  if (!out.error.empty()) return out;
  const OutlinerNode* dragged = find_node(nodes, dragged_id);
  if (dragged == nullptr) {
    out.error = "OutlinerDragNodeMissing:id=" +
                std::to_string(dragged_id);
    return out;
  }
  const OutlinerNode* target = find_node(nodes, target_id);
  if (target == nullptr) {
    out.error = "OutlinerDropTargetMissing:id=" +
                std::to_string(target_id);
    return out;
  }
  if (dragged->locked) {
    out.error = "OutlinerDragLockedNode:id=" +
                std::to_string(dragged_id) +
                ":name=" + dragged->name;
    return out;
  }
  if (target_id == dragged_id) {
    out.error = "OutlinerDropOnSelf:id=" +
                std::to_string(dragged_id) +
                ":position=" + drop_position_name(position);
    return out;
  }
  // Any position relative to a descendant would land the
  // node inside its own subtree (before/after a descendant
  // reparents under that descendant's parent chain).
  if (is_descendant(nodes, target_id, dragged_id)) {
    out.error = "OutlinerDropIntoOwnDescendant:dragged=" +
                std::to_string(dragged_id) +
                ":target=" + std::to_string(target_id) +
                ":position=" + drop_position_name(position);
    return out;
  }
  MoveDescriptor& m = out.move;
  m.dragged_id = dragged_id;
  m.target_id = target_id;
  m.position = position;
  m.old_parent = dragged->parent;
  m.new_parent = position == DropPosition::Inside
                     ? target_id
                     : target->parent;
  m.tree_revision = tree_revision;
  if (m.new_parent != 0) {
    const OutlinerNode* np = find_node(nodes, m.new_parent);
    if (np != nullptr && np->locked &&
        m.new_parent != m.old_parent) {
      out.error = "OutlinerDropIntoLockedParent:parent=" +
                  std::to_string(m.new_parent) +
                  ":name=" + np->name;
      return out;
    }
  }
  const std::vector<std::uint64_t> old_siblings =
      sibling_ids(nodes, m.old_parent);
  for (std::size_t i = 0; i < old_siblings.size(); ++i)
    if (old_siblings[i] == dragged_id) m.old_index = i;
  // Final index: sibling list of the new parent with the
  // dragged node removed, then the insertion point.
  std::vector<std::uint64_t> rest;
  for (std::uint64_t id : sibling_ids(nodes, m.new_parent))
    if (id != dragged_id) rest.push_back(id);
  if (position == DropPosition::Inside) {
    m.new_index = rest.size();
  } else {
    std::size_t at = rest.size();
    for (std::size_t i = 0; i < rest.size(); ++i)
      if (rest[i] == target_id) at = i;
    m.new_index =
        position == DropPosition::Before ? at : at + 1;
  }
  m.parent_changed = m.new_parent != m.old_parent;
  m.order_changed =
      m.parent_changed || m.new_index != m.old_index;
  m.noop = !m.order_changed;
  return out;
}

struct ApplyResult {
  std::string error;  // "" when applied (noop included)
  std::vector<OutlinerNode> nodes;  // list after the move
  bool ok() const { return error.empty(); }
};

// Apply a planned move to the live list. The descriptor
// is revalidated against the current tree: a revision
// mismatch (when tracked), a vanished node, or a parent
// that no longer matches the plan is a named stale
// refusal and the list is returned unchanged.
inline ApplyResult apply_move(
    const std::vector<OutlinerNode>& nodes,
    const MoveDescriptor& m,
    std::uint64_t current_revision = 0) {
  ApplyResult out;
  out.nodes = nodes;
  if (m.tree_revision != 0 && current_revision != 0 &&
      m.tree_revision != current_revision) {
    out.error = "OutlinerMoveStaleRevision:planned=" +
                std::to_string(m.tree_revision) +
                ":current=" + std::to_string(current_revision);
    return out;
  }
  const MovePlan replan = plan_move(nodes, m.dragged_id,
                                    m.target_id, m.position,
                                    m.tree_revision);
  if (!replan.ok()) {
    out.error = "OutlinerMoveStale:" + replan.error;
    return out;
  }
  if (replan.move.old_parent != m.old_parent ||
      replan.move.new_parent != m.new_parent ||
      replan.move.old_index != m.old_index ||
      replan.move.new_index != m.new_index) {
    out.error = "OutlinerMoveStaleTreeChanged:dragged=" +
                std::to_string(m.dragged_id);
    return out;
  }
  if (m.noop) return out;
  std::vector<OutlinerNode> rest;
  OutlinerNode dragged;
  for (const OutlinerNode& n : nodes) {
    if (n.id == m.dragged_id)
      dragged = n;
    else
      rest.push_back(n);
  }
  dragged.parent = m.new_parent;
  const std::vector<std::uint64_t> siblings =
      sibling_ids(rest, m.new_parent);
  std::size_t insert_at = rest.size();
  if (m.new_index < siblings.size()) {
    for (std::size_t i = 0; i < rest.size(); ++i)
      if (rest[i].id == siblings[m.new_index]) insert_at = i;
  } else if (!siblings.empty()) {
    for (std::size_t i = 0; i < rest.size(); ++i)
      if (rest[i].id == siblings.back()) insert_at = i + 1;
  }
  rest.insert(rest.begin() +
                  static_cast<std::ptrdiff_t>(insert_at),
              dragged);
  out.nodes = std::move(rest);
  out.error = validate_tree(out.nodes);
  if (!out.error.empty()) out.nodes = nodes;
  return out;
}

// ---- Drag state machine --------------------------------------
enum class DragPhase { Idle, Dragging };
inline const char* drag_phase_name(DragPhase p) {
  return p == DragPhase::Idle ? "idle" : "dragging";
}

struct DropResult {
  std::string error;  // "" when the drop produced a move
  MoveDescriptor move;
  bool ok() const { return error.empty(); }
};

// One drag gesture over a snapshot of the node list.
// hover() records the current target and its legality
// (for the drop indicator); drop() only succeeds on a
// legal hover and otherwise stays dragging with the
// named reason, so the gesture can continue or cancel.
class OutlinerDrag {
 public:
  std::string begin(const std::vector<OutlinerNode>& nodes,
                    std::uint64_t dragged_id,
                    std::uint64_t tree_revision = 0) {
    if (phase_ == DragPhase::Dragging)
      return "OutlinerDragAlreadyActive:dragged=" +
             std::to_string(dragged_id_);
    const std::string valid = validate_tree(nodes);
    if (!valid.empty()) return valid;
    const OutlinerNode* node = find_node(nodes, dragged_id);
    if (node == nullptr)
      return "OutlinerDragNodeMissing:id=" +
             std::to_string(dragged_id);
    if (node->locked)
      return "OutlinerDragLockedNode:id=" +
             std::to_string(dragged_id) + ":name=" + node->name;
    nodes_ = nodes;
    dragged_id_ = dragged_id;
    tree_revision_ = tree_revision;
    has_hover_ = false;
    hover_error_.clear();
    phase_ = DragPhase::Dragging;
    return "";
  }

  // Returns "" when the hovered drop is legal, else the
  // named reason (also kept for the drop indicator).
  std::string hover(std::uint64_t target_id,
                    DropPosition position) {
    if (phase_ != DragPhase::Dragging)
      return "OutlinerDragNotActive:hover";
    const MovePlan plan = plan_move(nodes_, dragged_id_,
                                    target_id, position,
                                    tree_revision_);
    has_hover_ = true;
    hover_target_ = target_id;
    hover_position_ = position;
    hover_error_ = plan.error;
    hover_move_ = plan.move;
    return hover_error_;
  }

  DropResult drop() {
    DropResult out;
    if (phase_ != DragPhase::Dragging) {
      out.error = "OutlinerDragNotActive:drop";
      return out;
    }
    if (!has_hover_) {
      out.error = "OutlinerDropNoTarget:dragged=" +
                  std::to_string(dragged_id_);
      return out;  // stays dragging
    }
    if (!hover_error_.empty()) {
      out.error = hover_error_;
      return out;  // stays dragging
    }
    out.move = hover_move_;
    reset();
    return out;
  }

  std::string cancel() {
    if (phase_ != DragPhase::Dragging)
      return "OutlinerDragNotActive:cancel";
    reset();
    return "";
  }

  DragPhase phase() const { return phase_; }
  bool dragging() const { return phase_ == DragPhase::Dragging; }
  std::uint64_t dragged_id() const { return dragged_id_; }
  bool has_hover() const { return has_hover_; }
  bool hover_legal() const {
    return has_hover_ && hover_error_.empty();
  }
  const std::string& hover_error() const { return hover_error_; }

 private:
  void reset() {
    phase_ = DragPhase::Idle;
    dragged_id_ = 0;
    tree_revision_ = 0;
    has_hover_ = false;
    hover_error_.clear();
    nodes_.clear();
  }
  DragPhase phase_ = DragPhase::Idle;
  std::vector<OutlinerNode> nodes_;
  std::uint64_t dragged_id_ = 0;
  std::uint64_t tree_revision_ = 0;
  bool has_hover_ = false;
  std::uint64_t hover_target_ = 0;
  DropPosition hover_position_ = DropPosition::After;
  std::string hover_error_;
  MoveDescriptor hover_move_;
};

inline std::string describe_move(const MoveDescriptor& m) {
  return "OutlinerMove dragged=" +
         std::to_string(m.dragged_id) + " target=" +
         std::to_string(m.target_id) + " position=" +
         drop_position_name(m.position) + " parent=" +
         std::to_string(m.old_parent) + "->" +
         std::to_string(m.new_parent) + " index=" +
         std::to_string(m.old_index) + "->" +
         std::to_string(m.new_index) +
         (m.noop ? " noop=true" : " noop=false") +
         " real_window=NOT_VERIFIED";
}

}  // namespace wf::editor::drag55
