#pragma once

// Shuttleforge editor step 6 (fifty-sixth cut, 2026-12-26):
// blueprint-style node graph, data layer. Nodes carry
// typed pins (one exec kind plus data kinds), links are
// validated at edit time (direction, pin type with the
// single Int->Float promotion, single-input occupancy,
// duplicate, self-link, cycle-would-form), and the
// execution schedule is a deterministic topological order
// (Kahn, smallest node id first among ready nodes), so
// the same graph always schedules identically regardless
// of insertion order. AICL script nodes map a .aicl/.aijs
// file (the two extensions are the exact same format)
// onto exec/data pins through the existing aicl_host
// validation; this layer never widens AiPolicy: the A3
// online channel is unauthorized here, an offline policy
// always denies AI execution by name, and a caller handing
// in an already-widened policy is refused by name too
// (ai_policy_widened=false on every result). Header-only;
// real-window canvas/mouse editing and in-engine AICL
// execution NOT_VERIFIED.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/framework/aicl_host.h"

namespace wf::editor::blueprint56 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kAiclExecutionVerified = false;
// A3 (AICL online channel) stays unauthorized in the
// editor data layer; nothing here can widen AiPolicy.
inline constexpr bool kA3OnlineAuthorized = false;
inline constexpr bool kAiPolicyWidened = false;

enum class PinType { Exec, Bool, Int, Float, String, Vec3, Object };
inline const char* pin_type_name(PinType t) {
  switch (t) {
    case PinType::Exec: return "exec";
    case PinType::Bool: return "bool";
    case PinType::Int: return "int";
    case PinType::Float: return "float";
    case PinType::String: return "string";
    case PinType::Vec3: return "vec3";
    case PinType::Object: return "object";
  }
  return "?";
}
// Exact match, plus the one implicit conversion a
// blueprint editor offers: Int feeds Float. Exec only
// ever connects to Exec; Float never narrows to Int.
inline bool pin_types_compatible(PinType from, PinType to,
                                 bool* promoted = nullptr) {
  if (promoted) *promoted = false;
  if (from == to) return true;
  if (from == PinType::Int && to == PinType::Float) {
    if (promoted) *promoted = true;
    return true;
  }
  return false;
}

enum class PinDirection { Input, Output };
struct Pin {
  std::string name;
  PinDirection direction = PinDirection::Input;
  PinType type = PinType::Exec;
};

enum class NodeKind {
  Event,        // entry point, exec out only
  Function,     // exec in/out plus data pins
  Branch,       // exec in, bool in, True/False exec out
  VariableGet,  // data out only
  VariableSet,  // exec in/out plus data in/out
  AiclScript,   // .aicl/.aijs file mapped onto pins
  Return,       // exec in only
};
inline const char* node_kind_name(NodeKind k) {
  switch (k) {
    case NodeKind::Event: return "event";
    case NodeKind::Function: return "function";
    case NodeKind::Branch: return "branch";
    case NodeKind::VariableGet: return "variable_get";
    case NodeKind::VariableSet: return "variable_set";
    case NodeKind::AiclScript: return "aicl_script";
    case NodeKind::Return: return "return";
  }
  return "?";
}

struct GraphNode {
  std::uint64_t id = 0;
  std::string title;
  NodeKind kind = NodeKind::Function;
  std::vector<Pin> pins;
  double x = 0.0;  // canvas position, editor units
  double y = 0.0;
  // AiclScript nodes only; empty on every other kind.
  std::string script_path;
  bool script_uses_ai = false;  // ASK/THINK/AIAPI present
  const Pin* find_pin(const std::string& name) const {
    for (const Pin& p : pins)
      if (p.name == name) return &p;
    return nullptr;
  }
};

struct Link {
  std::uint64_t from_node = 0;
  std::string from_pin;
  std::uint64_t to_node = 0;
  std::string to_pin;
  bool operator==(const Link& o) const {
    return from_node == o.from_node && from_pin == o.from_pin &&
           to_node == o.to_node && to_pin == o.to_pin;
  }
};

struct LinkResult {
  std::string error;  // "" when the link was added
  bool promoted = false;  // Int->Float conversion on this link
  bool ok() const { return error.empty(); }
};
struct RemoveResult {
  std::string error;
  std::size_t removed_links = 0;
  bool ok() const { return error.empty(); }
};
struct OrderResult {
  std::string error;
  std::vector<std::uint64_t> order;  // node ids, schedule order
  bool ok() const { return error.empty(); }
};

class NodeGraph {
 public:
  const std::vector<GraphNode>& nodes() const { return nodes_; }
  const std::vector<Link>& links() const { return links_; }
  std::uint64_t revision() const { return revision_; }
  const GraphNode* find_node(std::uint64_t id) const {
    for (const GraphNode& n : nodes_)
      if (n.id == id) return &n;
    return nullptr;
  }
  // The single link feeding an input pin, or nullptr.
  const Link* input_link(std::uint64_t node,
                         const std::string& pin) const {
    for (const Link& l : links_)
      if (l.to_node == node && l.to_pin == pin) return &l;
    return nullptr;
  }
  std::vector<Link> output_links(std::uint64_t node,
                                 const std::string& pin) const {
    std::vector<Link> out;
    for (const Link& l : links_)
      if (l.from_node == node && l.from_pin == pin)
        out.push_back(l);
    std::sort(out.begin(), out.end(),
              [](const Link& a, const Link& b) {
                if (a.to_node != b.to_node)
                  return a.to_node < b.to_node;
                return a.to_pin < b.to_pin;
              });
    return out;
  }

  std::string add_node(GraphNode node) {
    if (node.id == 0) return "NodeGraphNodeIdZero";
    if (find_node(node.id))
      return "NodeGraphDuplicateNodeId:id=" +
             std::to_string(node.id);
    if (node.title.empty())
      return "NodeGraphNodeTitleEmpty:id=" +
             std::to_string(node.id);
    if (!std::isfinite(node.x) || !std::isfinite(node.y))
      return "NodeGraphNodePositionNotFinite:id=" +
             std::to_string(node.id);
    std::set<std::string> seen;
    for (const Pin& p : node.pins) {
      if (p.name.empty())
        return "NodeGraphPinNameEmpty:node=" +
               std::to_string(node.id);
      if (!seen.insert(p.name).second)
        return "NodeGraphPinDuplicate:node=" +
               std::to_string(node.id) + ":pin=" + p.name;
    }
    if (node.kind == NodeKind::AiclScript) {
      const std::string ext =
          wf::aicl_host::lower_ext(node.script_path);
      if (ext != ".aicl" && ext != ".aijs")
        return "NodeGraphScriptExtensionInvalid:path=" +
               node.script_path + ":expected=.aicl|.aijs";
    } else if (!node.script_path.empty()) {
      return "NodeGraphScriptPathOnNonScriptNode:node=" +
             std::to_string(node.id) + ":kind=" +
             node_kind_name(node.kind);
    }
    nodes_.push_back(std::move(node));
    ++revision_;
    return "";
  }

  RemoveResult remove_node(std::uint64_t id) {
    RemoveResult out;
    auto it = std::find_if(nodes_.begin(), nodes_.end(),
                           [&](const GraphNode& n) {
                             return n.id == id;
                           });
    if (it == nodes_.end()) {
      out.error = "NodeGraphNodeMissing:id=" + std::to_string(id);
      return out;
    }
    const std::size_t before = links_.size();
    links_.erase(std::remove_if(links_.begin(), links_.end(),
                                [&](const Link& l) {
                                  return l.from_node == id ||
                                         l.to_node == id;
                                }),
                 links_.end());
    out.removed_links = before - links_.size();
    nodes_.erase(it);
    ++revision_;
    return out;
  }

  std::string move_node(std::uint64_t id, double x, double y) {
    if (!std::isfinite(x) || !std::isfinite(y))
      return "NodeGraphNodePositionNotFinite:id=" +
             std::to_string(id);
    for (GraphNode& n : nodes_) {
      if (n.id != id) continue;
      n.x = x;
      n.y = y;
      ++revision_;
      return "";
    }
    return "NodeGraphNodeMissing:id=" + std::to_string(id);
  }

  // Validates direction, type, duplicate, single-input
  // occupancy and cycle-would-form, in that order; a
  // refusal leaves the graph untouched. Output pins fan
  // out freely; an input pin takes exactly one link
  // (exec inputs included).
  LinkResult add_link(const Link& link) {
    LinkResult out;
    const GraphNode* from = find_node(link.from_node);
    if (!from) {
      out.error = "NodeGraphLinkFromNodeMissing:id=" +
                  std::to_string(link.from_node);
      return out;
    }
    const GraphNode* to = find_node(link.to_node);
    if (!to) {
      out.error = "NodeGraphLinkToNodeMissing:id=" +
                  std::to_string(link.to_node);
      return out;
    }
    const Pin* fp = from->find_pin(link.from_pin);
    if (!fp) {
      out.error = "NodeGraphLinkFromPinMissing:node=" +
                  std::to_string(link.from_node) +
                  ":pin=" + link.from_pin;
      return out;
    }
    const Pin* tp = to->find_pin(link.to_pin);
    if (!tp) {
      out.error = "NodeGraphLinkToPinMissing:node=" +
                  std::to_string(link.to_node) +
                  ":pin=" + link.to_pin;
      return out;
    }
    if (link.from_node == link.to_node) {
      out.error = "NodeGraphSelfLink:node=" +
                  std::to_string(link.from_node);
      return out;
    }
    if (fp->direction != PinDirection::Output ||
        tp->direction != PinDirection::Input) {
      out.error = "NodeGraphLinkDirectionInvalid:from=" +
                  link.from_pin + ":to=" + link.to_pin +
                  ":expected=output->input";
      return out;
    }
    bool promoted = false;
    if (!pin_types_compatible(fp->type, tp->type, &promoted)) {
      out.error = "NodeGraphPinTypeMismatch:from=" +
                  std::string(pin_type_name(fp->type)) +
                  ":to=" + pin_type_name(tp->type);
      return out;
    }
    for (const Link& l : links_) {
      if (l == link) {
        out.error = "NodeGraphLinkDuplicate:from=" +
                    std::to_string(link.from_node) + "." +
                    link.from_pin + ":to=" +
                    std::to_string(link.to_node) + "." +
                    link.to_pin;
        return out;
      }
    }
    if (const Link* occ = input_link(link.to_node, link.to_pin)) {
      out.error = "NodeGraphInputPinOccupied:node=" +
                  std::to_string(link.to_node) +
                  ":pin=" + link.to_pin + ":existing_from=" +
                  std::to_string(occ->from_node) + "." +
                  occ->from_pin;
      return out;
    }
    if (reachable(link.to_node, link.from_node)) {
      out.error = "NodeGraphCycleWouldForm:from=" +
                  std::to_string(link.from_node) +
                  ":to=" + std::to_string(link.to_node);
      return out;
    }
    links_.push_back(link);
    ++revision_;
    out.promoted = promoted;
    return out;
  }

  RemoveResult remove_link(const Link& link) {
    RemoveResult out;
    auto it = std::find(links_.begin(), links_.end(), link);
    if (it == links_.end()) {
      out.error = "NodeGraphLinkMissing:from=" +
                  std::to_string(link.from_node) + "." +
                  link.from_pin + ":to=" +
                  std::to_string(link.to_node) + "." +
                  link.to_pin;
      return out;
    }
    links_.erase(it);
    out.removed_links = 1;
    ++revision_;
    return out;
  }

  // Editor "break link" on one input pin.
  RemoveResult disconnect_input(std::uint64_t node,
                                const std::string& pin) {
    RemoveResult out;
    const GraphNode* n = find_node(node);
    if (!n) {
      out.error =
          "NodeGraphNodeMissing:id=" + std::to_string(node);
      return out;
    }
    const Pin* p = n->find_pin(pin);
    if (!p) {
      out.error = "NodeGraphPinMissing:node=" +
                  std::to_string(node) + ":pin=" + pin;
      return out;
    }
    if (p->direction != PinDirection::Input) {
      out.error = "NodeGraphDisconnectNotInput:node=" +
                  std::to_string(node) + ":pin=" + pin;
      return out;
    }
    const Link* occ = input_link(node, pin);
    if (!occ) {
      out.error = "NodeGraphInputNotConnected:node=" +
                  std::to_string(node) + ":pin=" + pin;
      return out;
    }
    return remove_link(*occ);
  }

  // Whole-graph revalidation (the edit ops already enforce
  // these; this catches a graph assembled any other way
  // and reports in deterministic node-id order).
  std::string validate() const {
    std::vector<const GraphNode*> sorted;
    for (const GraphNode& n : nodes_) sorted.push_back(&n);
    std::sort(sorted.begin(), sorted.end(),
              [](const GraphNode* a, const GraphNode* b) {
                return a->id < b->id;
              });
    std::set<std::uint64_t> ids;
    for (const GraphNode* n : sorted) {
      if (n->id == 0) return "NodeGraphNodeIdZero";
      if (!ids.insert(n->id).second)
        return "NodeGraphDuplicateNodeId:id=" +
               std::to_string(n->id);
    }
    std::set<std::pair<std::uint64_t, std::string>> occupied;
    for (const Link& l : links_) {
      const GraphNode* from = find_node(l.from_node);
      const GraphNode* to = find_node(l.to_node);
      if (!from || !to)
        return "NodeGraphLinkNodeMissing:from=" +
               std::to_string(l.from_node) + ":to=" +
               std::to_string(l.to_node);
      const Pin* fp = from->find_pin(l.from_pin);
      const Pin* tp = to->find_pin(l.to_pin);
      if (!fp || !tp)
        return "NodeGraphLinkPinMissing:from=" + l.from_pin +
               ":to=" + l.to_pin;
      if (!pin_types_compatible(fp->type, tp->type))
        return "NodeGraphPinTypeMismatch:from=" +
               std::string(pin_type_name(fp->type)) +
               ":to=" + pin_type_name(tp->type);
      if (!occupied.emplace(l.to_node, l.to_pin).second)
        return "NodeGraphInputPinOccupied:node=" +
               std::to_string(l.to_node) + ":pin=" + l.to_pin;
    }
    const OrderResult ord = execution_order();
    if (!ord.ok()) return ord.error;
    return "";
  }

  // Deterministic schedule over exec+data links together
  // (data producers run before their consumers): Kahn's
  // algorithm, smallest ready node id first. Insertion
  // order never affects the result.
  OrderResult execution_order() const {
    OrderResult out;
    std::map<std::uint64_t, std::set<std::uint64_t>> edges;
    std::map<std::uint64_t, std::size_t> indegree;
    for (const GraphNode& n : nodes_) {
      edges[n.id];
      indegree[n.id] = 0;
    }
    for (const Link& l : links_) {
      if (!edges.count(l.from_node) || !edges.count(l.to_node))
        continue;  // validate() names dangling links
      if (edges[l.from_node].insert(l.to_node).second)
        ++indegree[l.to_node];
    }
    std::set<std::uint64_t> ready;
    for (const auto& [id, d] : indegree)
      if (d == 0) ready.insert(id);
    while (!ready.empty()) {
      const std::uint64_t id = *ready.begin();
      ready.erase(ready.begin());
      out.order.push_back(id);
      for (const std::uint64_t next : edges[id])
        if (--indegree[next] == 0) ready.insert(next);
    }
    if (out.order.size() != nodes_.size()) {
      out.error = "NodeGraphCycle:nodes=" +
                  std::to_string(nodes_.size()) +
                  ":scheduled=" +
                  std::to_string(out.order.size());
      out.order.clear();
    }
    return out;
  }

  // Event nodes with no incoming exec link, id order.
  std::vector<std::uint64_t> entry_points() const {
    std::vector<std::uint64_t> out;
    for (const GraphNode& n : nodes_) {
      if (n.kind != NodeKind::Event) continue;
      bool fed = false;
      for (const Link& l : links_) {
        if (l.to_node != n.id) continue;
        const Pin* p = n.find_pin(l.to_pin);
        if (p && p->type == PinType::Exec) fed = true;
      }
      if (!fed) out.push_back(n.id);
    }
    std::sort(out.begin(), out.end());
    return out;
  }

  // Exec-only walk from an entry node: depth-first,
  // exec-out links in (to_node, to_pin) order, each node
  // visited once. Data links do not extend the chain.
  OrderResult exec_chain_from(std::uint64_t entry) const {
    OrderResult out;
    if (!find_node(entry)) {
      out.error =
          "NodeGraphNodeMissing:id=" + std::to_string(entry);
      return out;
    }
    std::set<std::uint64_t> visited;
    std::vector<std::uint64_t> stack{entry};
    while (!stack.empty()) {
      const std::uint64_t id = stack.back();
      stack.pop_back();
      if (!visited.insert(id).second) continue;
      out.order.push_back(id);
      const GraphNode* n = find_node(id);
      std::vector<Link> next;
      for (const Pin& p : n->pins) {
        if (p.direction != PinDirection::Output ||
            p.type != PinType::Exec)
          continue;
        for (const Link& l : output_links(id, p.name))
          next.push_back(l);
      }
      std::sort(next.begin(), next.end(),
                [](const Link& a, const Link& b) {
                  if (a.to_node != b.to_node)
                    return a.to_node < b.to_node;
                  return a.to_pin < b.to_pin;
                });
      // Push reversed so the smallest target pops first.
      for (auto it = next.rbegin(); it != next.rend(); ++it)
        stack.push_back(it->to_node);
    }
    return out;
  }

 private:
  // Can `from` reach `target` following link direction?
  bool reachable(std::uint64_t from, std::uint64_t target) const {
    std::set<std::uint64_t> seen;
    std::vector<std::uint64_t> stack{from};
    while (!stack.empty()) {
      const std::uint64_t id = stack.back();
      stack.pop_back();
      if (id == target) return true;
      if (!seen.insert(id).second) continue;
      for (const Link& l : links_)
        if (l.from_node == id) stack.push_back(l.to_node);
    }
    return false;
  }

  std::vector<GraphNode> nodes_;
  std::vector<Link> links_;
  std::uint64_t revision_ = 0;
};

// ---- node factories (editor palette defaults) ----------------
inline GraphNode make_event_node(std::uint64_t id,
                                 std::string title) {
  GraphNode n;
  n.id = id;
  n.title = std::move(title);
  n.kind = NodeKind::Event;
  n.pins = {{"Out", PinDirection::Output, PinType::Exec}};
  return n;
}
inline GraphNode make_branch_node(std::uint64_t id) {
  GraphNode n;
  n.id = id;
  n.title = "Branch";
  n.kind = NodeKind::Branch;
  n.pins = {{"In", PinDirection::Input, PinType::Exec},
            {"Condition", PinDirection::Input, PinType::Bool},
            {"True", PinDirection::Output, PinType::Exec},
            {"False", PinDirection::Output, PinType::Exec}};
  return n;
}
inline GraphNode make_function_node(
    std::uint64_t id, std::string title,
    std::vector<Pin> data_pins = {}) {
  GraphNode n;
  n.id = id;
  n.title = std::move(title);
  n.kind = NodeKind::Function;
  n.pins = {{"In", PinDirection::Input, PinType::Exec},
            {"Out", PinDirection::Output, PinType::Exec}};
  for (Pin& p : data_pins) n.pins.push_back(std::move(p));
  return n;
}

// ---- AICL script node mapping --------------------------------
struct AiclNodeResult {
  std::string error;
  GraphNode node;
  bool ai_policy_widened = kAiPolicyWidened;  // always false
  bool ok() const { return error.empty(); }
};

// Map a .aicl/.aijs script onto a node: exec In/Out plus
// Args (string in) and Result (string out). Validation
// goes through aicl_host::validate_script (extension,
// size, binary), so the editor accepts exactly what the
// host adapter accepts; uses_ai is recorded, never run.
inline AiclNodeResult make_aicl_script_node(
    std::uint64_t id, const std::string& path,
    const std::string& source,
    const wf::aicl_host::SandboxLimits& limits = {}) {
  AiclNodeResult out;
  wf::aicl_host::ScriptInfo info;
  const wf::aicl_host::AiclError e =
      wf::aicl_host::validate_script(path, source, limits,
                                     &info);
  if (e != wf::aicl_host::AiclError::None) {
    out.error = "NodeGraphAiclScriptInvalid:path=" + path +
                ":host_error=" +
                wf::aicl_host::aicl_error_name(e);
    return out;
  }
  GraphNode n;
  n.id = id;
  n.title = path;
  n.kind = NodeKind::AiclScript;
  n.script_path = path;
  n.script_uses_ai = info.uses_ai;
  n.pins = {{"In", PinDirection::Input, PinType::Exec},
            {"Args", PinDirection::Input, PinType::String},
            {"Out", PinDirection::Output, PinType::Exec},
            {"Result", PinDirection::Output, PinType::String}};
  out.node = std::move(n);
  return out;
}

struct AiclMapping {
  std::string error;
  std::string script_path;
  std::string extension;  // ".aicl" or ".aijs", same format
  bool uses_ai = false;
  bool ai_policy_widened = kAiPolicyWidened;  // always false
  bool ok() const { return error.empty(); }
};
inline AiclMapping aicl_node_mapping(const GraphNode& node) {
  AiclMapping out;
  if (node.kind != NodeKind::AiclScript) {
    out.error = "NodeGraphNotAiclScriptNode:node=" +
                std::to_string(node.id) + ":kind=" +
                node_kind_name(node.kind);
    return out;
  }
  out.script_path = node.script_path;
  out.extension = wf::aicl_host::lower_ext(node.script_path);
  out.uses_ai = node.script_uses_ai;
  return out;
}

// May this node execute under `policy`? A script that
// never touches the AI channel runs offline fine. One
// that does is always refused in this layer: offline
// (the AiPolicy default) denies by name, and a policy
// that arrives already widened is refused too, because
// A3 online authorization is not the editor's to grant.
// Non-script nodes need no AI authorization.
inline std::string authorize_node_execution(
    const GraphNode& node, const wf::aicl_host::AiPolicy& policy) {
  if (node.kind != NodeKind::AiclScript || !node.script_uses_ai)
    return "";
  if (!policy.online_allowed)
    return "NodeGraphAiOnlineDenied:node=" +
           std::to_string(node.id) +
           ":policy=offline:A3=unauthorized:host_error=" +
           wf::aicl_host::aicl_error_name(
               policy.authorize("ASK"));
  return "NodeGraphAiPolicyWideningRefused:node=" +
         std::to_string(node.id) +
         ":A3=unauthorized:ai_policy_widened=false";
}

inline std::string describe_graph(const NodeGraph& g) {
  return "NodeGraph nodes=" + std::to_string(g.nodes().size()) +
         " links=" + std::to_string(g.links().size()) +
         " entries=" + std::to_string(g.entry_points().size()) +
         " revision=" + std::to_string(g.revision()) +
         " ai_policy_widened=false"
         " real_window=NOT_VERIFIED"
         " aicl_execution=NOT_VERIFIED";
}

}  // namespace wf::editor::blueprint56
