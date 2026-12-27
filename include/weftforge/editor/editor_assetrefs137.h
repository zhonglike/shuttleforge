#pragma once

// Shuttleforge editor, 137th cut B group
// (2026-12-27): asset reference graph data layer
// (who references whom), mounted as a section of
// the existing Content Browser panel
// (panels76 draw_content_browser, panel id
// content_import, already live in EditorApp).
// Registration verdict: a section, not a panel --
// nothing registers, the app registry stays at 68
// panels, the i18n app table stays 114 entries
// and the palette catalog is unchanged. The
// section copy is English only, matching the
// existing Content Browser copy, so no authored
// CJK is drawn and the CJK merge count stays
// 359: ripple zero.
//
// What existed before: the Content Browser listed
// manifest/scan entries (panels::content_merged)
// and asset_library answered which scene objects
// reference one asset, but there was no asset-to-
// asset reference graph: no in/out edge queries,
// no orphan list, no cycle report, and a
// reference to a deleted asset had nowhere to
// stand named. This cut adds that graph:
//
//   1. Graph (Graph137): nodes are assets
//      (id / project-relative path / kind, plus
//      an entry/root flag with a named reason);
//      edges are references (from_id -> to_id)
//      carrying a relation token and the source
//      location the reference was found at
//      (e.g. "assets/hero.wfmat:base_color_map").
//      Nodes live in an id-ordered map and edges
//      in a sorted vector, so every query and
//      the serialized form are deterministic.
//   2. Queries: in_edges137 (who references
//      this asset) and out_edges137 (what this
//      asset references), each row naming both
//      endpoint paths and its dangling state;
//      dependencies137 / dependents137 walk the
//      transitive closure. Querying an id with
//      no node is not an error: the rows stand
//      and node_exists=false names the gap.
//   3. Orphans (orphans137): nodes with no
//      in-edge from an existing node and no
//      entry flag. An in-edge whose source node
//      is gone does not rescue an orphan; it is
//      a dangling row, counted separately.
//   4. Cycles (cycles137): iterative DFS over
//      existing nodes in id order, one named
//      closed path per back edge ("a -> b -> a"),
//      canonical-rotation deduped, self-loops
//      included, capped with a truncated flag
//      instead of silently dropping the rest.
//      This reports a cycle set that witnesses
//      every back edge, not every elementary
//      cycle (that enumeration is exponential).
//   5. Dangling references (dangling_edges137):
//      edges whose source and/or target node is
//      missing are kept and reported by name,
//      never silently dropped -- including after
//      remove_node137, which leaves the edges
//      standing as dangling rows on purpose.
//   6. Transactions: add/remove node, add/remove
//      edge, set entry flag, an all-or-nothing
//      batch of operations, and sync_nodes137
//      (replace the node set, keep the edges).
//      Each validates first and commits a
//      candidate copy only when the postcondition
//      holds, so a named refusal (duplicate id /
//      path / edge, missing node / edge, invalid
//      field, empty batch, null graph) leaves
//      the graph byte-identical. Receipts record
//      what moved, including how many edges a
//      removal left dangling.
//   7. Strict serialization: canonical text
//      (header, sorted node lines, sorted edge
//      lines, count footer), percent-escaped
//      fields. parse137 refuses by name on a bad
//      header, unknown line, wrong field count,
//      bad escape, out-of-order or duplicate
//      rows, invalid fields, count mismatch,
//      missing footer or trailing content, and
//      leaves the output graph untouched.
//      Dangling edges round-trip: they are data,
//      not corruption.
//   8. Section render (render_section137):
//      summary, node rows with in/out counts and
//      entry/orphan tags, a per-node Select
//      button, the selected asset's referrers
//      and references with source locations,
//      plus orphan / cycle / dangling lists,
//      drawn inside the Content Browser window.
//
// EditorApp mount: each frame the app syncs the
// node set from the asset manifest (id / path /
// kind) and marks assets referenced by scene
// document objects (mesh / material components)
// as entry roots with reason "scene_reference",
// so scene-used assets are not reported as
// orphans. The sync is authoritative for the
// node set and entry flags; edges survive it.
// Honest gaps: no importer extracts asset-to-
// asset edges from asset files yet, so in the
// running editor the edge set only holds what
// was recorded through this API or parsed from
// the serialized form -- an empty edge set is
// shown as empty, never invented. Real window /
// real click / GPU upload NOT_VERIFIED
// (injected ImGui IO + CPU rasterisation only);
// EditorApp::frame needs an RHI device, so the
// whole-window evidence mirrors the editor
// chrome around the real Content Browser panel,
// it is not a captured EditorApp frame. A3 is
// not authorised (a3_online_authorized=false);
// no claim of surpassing UE is made. Including
// this header needs the vendored ImGui include
// path; only .cpp files and tests include it.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below 15.

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"

namespace wf::editor::assetrefs137 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuUploadVerified = false;
// No importer extracts edges from asset files yet.
inline constexpr bool kEdgeExtractionDone = false;
// Mounted by this cut as a section of the
// existing Content Browser panel (panels76
// draw_content_browser).
inline constexpr bool kEditorAppMounted = true;
// A section, not a panel: no registry entry,
// count stays 68.
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInContentBrowser = true;
inline constexpr std::size_t kAppPanelCount137 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
// Rows the section draws per list before the
// "+N more" line; counts always stay exact.
inline constexpr std::size_t kSectionRowCap137 = 24;
inline constexpr std::size_t kDefaultCycleCap137 = 64;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("AssetRefs137:") + name + ":" + ctx;
}
inline bool is_id_char(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
         (c >= '0' && c <= '9') || c == '.' || c == '_' ||
         c == '-' || c == '/' || c == ':';
}
inline bool is_token_char(char c) {
  return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
         c == '_';
}
inline bool has_control(const std::string& text) {
  for (char c : text)
    if (static_cast<unsigned char>(c) < 0x20 ||
        static_cast<unsigned char>(c) == 0x7f)
      return true;
  return false;
}
}  // namespace detail

// ---- Graph model ----------------------------------

struct Node137 {
  std::string id;    // asset id (manifest hex or token)
  std::string path;  // project-relative, forward slashes
  std::string kind;  // mesh/texture/material/script/
                     // scene/audio/prefab/other
  bool entry = false;  // root: never an orphan
  std::string entry_reason;  // named, iff entry
  bool operator==(const Node137& other) const {
    return id == other.id && path == other.path &&
           kind == other.kind && entry == other.entry &&
           entry_reason == other.entry_reason;
  }
};

struct Edge137 {
  std::string from_id;  // referencing asset
  std::string to_id;    // referenced asset
  std::string relation;        // token, e.g. uses_texture
  std::string source_location; // where the ref was found
  bool operator==(const Edge137& other) const {
    return from_id == other.from_id && to_id == other.to_id &&
           relation == other.relation &&
           source_location == other.source_location;
  }
  bool operator<(const Edge137& other) const {
    if (from_id != other.from_id)
      return from_id < other.from_id;
    if (to_id != other.to_id) return to_id < other.to_id;
    if (relation != other.relation)
      return relation < other.relation;
    return source_location < other.source_location;
  }
};

struct Graph137 {
  std::map<std::string, Node137> nodes;  // by id
  std::vector<Edge137> edges;            // sorted, unique
  bool operator==(const Graph137& other) const {
    return nodes == other.nodes && edges == other.edges;
  }
};

inline bool kind_known137(const std::string& kind) {
  return kind == "mesh" || kind == "texture" ||
         kind == "material" || kind == "script" ||
         kind == "scene" || kind == "audio" ||
         kind == "prefab" || kind == "other";
}

// "" when the node may enter a graph.
inline std::string validate_node137(const Node137& node) {
  if (node.id.empty() ||
      !std::all_of(node.id.begin(), node.id.end(),
                   detail::is_id_char))
    return detail::err("NodeIdInvalid", "id=" + node.id);
  const std::string& path = node.path;
  if (path.empty() || path.front() == '/' ||
      path.back() == '/' ||
      path.find('\\') != std::string::npos ||
      path.find("//") != std::string::npos ||
      path == ".." || path.rfind("../", 0) == 0 ||
      path.find("/../") != std::string::npos ||
      (path.size() >= 3 &&
       path.compare(path.size() - 3, 3, "/..") == 0) ||
      detail::has_control(path))
    return detail::err("NodePathInvalid",
                       "id=" + node.id + ":path=" + path);
  if (!kind_known137(node.kind))
    return detail::err("NodeKindUnknown",
                       "id=" + node.id + ":kind=" + node.kind);
  if (node.entry && node.entry_reason.empty())
    return detail::err("EntryReasonMissing", "id=" + node.id);
  if (!node.entry && !node.entry_reason.empty())
    return detail::err("EntryReasonWithoutEntry",
                       "id=" + node.id);
  if (detail::has_control(node.entry_reason))
    return detail::err("EntryReasonInvalid", "id=" + node.id);
  return "";
}

// "" when the edge may enter a graph. Missing
// endpoints are allowed: the edge stands as a
// dangling row instead of being dropped.
inline std::string validate_edge137(const Edge137& edge) {
  const std::string ctx = "from=" + edge.from_id +
                          ":to=" + edge.to_id;
  if (edge.from_id.empty() ||
      !std::all_of(edge.from_id.begin(), edge.from_id.end(),
                   detail::is_id_char))
    return detail::err("EdgeFromIdInvalid", ctx);
  if (edge.to_id.empty() ||
      !std::all_of(edge.to_id.begin(), edge.to_id.end(),
                   detail::is_id_char))
    return detail::err("EdgeToIdInvalid", ctx);
  if (edge.relation.empty() ||
      !std::all_of(edge.relation.begin(),
                   edge.relation.end(), detail::is_token_char))
    return detail::err("EdgeRelationInvalid",
                       ctx + ":relation=" + edge.relation);
  if (edge.source_location.empty() ||
      detail::has_control(edge.source_location))
    return detail::err("EdgeSourceLocationInvalid", ctx);
  return "";
}

// "" when the whole graph satisfies the
// invariants (valid rows, unique paths, edges
// sorted and unique). Dangling edges pass.
inline std::string validate_graph137(const Graph137& graph) {
  std::set<std::string> paths;
  for (const auto& entry : graph.nodes) {
    if (entry.first != entry.second.id)
      return detail::err("NodeKeyMismatch",
                         "key=" + entry.first +
                             ":id=" + entry.second.id);
    const std::string error = validate_node137(entry.second);
    if (!error.empty()) return error;
    if (!paths.insert(entry.second.path).second)
      return detail::err("NodePathDuplicate",
                         "path=" + entry.second.path);
  }
  for (std::size_t i = 0; i < graph.edges.size(); ++i) {
    const std::string error = validate_edge137(graph.edges[i]);
    if (!error.empty()) return error;
    if (i > 0 && !(graph.edges[i - 1] < graph.edges[i]))
      return detail::err(
          "EdgesNotSortedUnique",
          "from=" + graph.edges[i].from_id +
              ":to=" + graph.edges[i].to_id);
  }
  return "";
}

inline const Node137* find_node137(const Graph137& graph,
                                   const std::string& id) {
  const auto it = graph.nodes.find(id);
  return it == graph.nodes.end() ? nullptr : &it->second;
}

// ---- Edge rows / queries --------------------------

enum class EdgeState137 {
  Ok,
  DanglingFrom,  // referencing asset gone
  DanglingTo,    // referenced asset gone
  DanglingBoth,
};

inline const char* edge_state_name137(EdgeState137 state) {
  switch (state) {
    case EdgeState137::Ok: return "ok";
    case EdgeState137::DanglingFrom: return "dangling_from";
    case EdgeState137::DanglingTo: return "dangling_to";
    case EdgeState137::DanglingBoth: return "dangling_both";
  }
  return "unknown";
}

struct EdgeRow137 {
  Edge137 edge;
  EdgeState137 state = EdgeState137::Ok;
  std::string from_path;  // "" when the node is gone
  std::string to_path;
  bool dangling() const { return state != EdgeState137::Ok; }
};

inline EdgeRow137 make_row137(const Graph137& graph,
                              const Edge137& edge) {
  EdgeRow137 row;
  row.edge = edge;
  const Node137* from = find_node137(graph, edge.from_id);
  const Node137* to = find_node137(graph, edge.to_id);
  if (from != nullptr) row.from_path = from->path;
  if (to != nullptr) row.to_path = to->path;
  if (from == nullptr && to == nullptr)
    row.state = EdgeState137::DanglingBoth;
  else if (from == nullptr)
    row.state = EdgeState137::DanglingFrom;
  else if (to == nullptr)
    row.state = EdgeState137::DanglingTo;
  return row;
}

// One edge as a single named line; a missing
// endpoint stands as its id plus the state tag.
inline std::string edge_text137(const EdgeRow137& row) {
  std::string out =
      (row.from_path.empty() ? row.edge.from_id
                             : row.from_path) +
      " -> " +
      (row.to_path.empty() ? row.edge.to_id : row.to_path) +
      " [" + row.edge.relation + "] at " +
      row.edge.source_location;
  if (row.dangling()) {
    out += " (";
    out += edge_state_name137(row.state);
    out += ")";
  }
  return out;
}

struct Query137 {
  std::string error;  // named; rows empty on error
  std::string id;
  bool node_exists = false;
  std::vector<EdgeRow137> rows;
  bool ok() const { return error.empty(); }
};

// Who references this asset (in-edges).
inline Query137 in_edges137(const Graph137& graph,
                            const std::string& id) {
  Query137 out;
  out.id = id;
  if (id.empty()) {
    out.error = detail::err("QueryIdEmpty", "in_edges");
    return out;
  }
  out.node_exists = find_node137(graph, id) != nullptr;
  for (const Edge137& edge : graph.edges)
    if (edge.to_id == id) out.rows.push_back(make_row137(graph, edge));
  return out;
}

// What this asset references (out-edges).
inline Query137 out_edges137(const Graph137& graph,
                             const std::string& id) {
  Query137 out;
  out.id = id;
  if (id.empty()) {
    out.error = detail::err("QueryIdEmpty", "out_edges");
    return out;
  }
  out.node_exists = find_node137(graph, id) != nullptr;
  for (const Edge137& edge : graph.edges)
    if (edge.from_id == id)
      out.rows.push_back(make_row137(graph, edge));
  return out;
}

inline std::vector<EdgeRow137> dangling_edges137(
    const Graph137& graph) {
  std::vector<EdgeRow137> out;
  for (const Edge137& edge : graph.edges) {
    EdgeRow137 row = make_row137(graph, edge);
    if (row.dangling()) out.push_back(row);
  }
  return out;
}

struct NodeRow137 {
  Node137 node;
  std::size_t in_count = 0;   // from existing nodes
  std::size_t out_count = 0;  // to existing nodes
  bool orphan = false;
};

inline std::vector<NodeRow137> node_rows137(
    const Graph137& graph) {
  std::map<std::string, std::size_t> in_counts;
  std::map<std::string, std::size_t> out_counts;
  for (const Edge137& edge : graph.edges) {
    const bool from_exists =
        find_node137(graph, edge.from_id) != nullptr;
    const bool to_exists =
        find_node137(graph, edge.to_id) != nullptr;
    if (from_exists && to_exists) {
      ++in_counts[edge.to_id];
      ++out_counts[edge.from_id];
    }
  }
  std::vector<NodeRow137> out;
  for (const auto& entry : graph.nodes) {
    NodeRow137 row;
    row.node = entry.second;
    row.in_count = in_counts[entry.first];
    row.out_count = out_counts[entry.first];
    row.orphan = row.in_count == 0 && !row.node.entry;
    out.push_back(row);
  }
  return out;
}

// No in-edge from an existing node, not an entry.
inline std::vector<Node137> orphans137(
    const Graph137& graph) {
  std::vector<Node137> out;
  for (const NodeRow137& row : node_rows137(graph))
    if (row.orphan) out.push_back(row.node);
  return out;
}

// Transitive closure over existing nodes only.
// forward=true: everything id (transitively)
// references; forward=false: everything that
// (transitively) references id. Sorted ids, the
// start id itself excluded even inside a cycle.
inline Query137 closure137(const Graph137& graph,
                           const std::string& id,
                           bool forward,
                           std::vector<std::string>* ids) {
  Query137 out;
  out.id = id;
  if (ids == nullptr) {
    out.error = detail::err("NullOutput", "closure");
    return out;
  }
  if (find_node137(graph, id) == nullptr) {
    out.error = detail::err("NodeMissing", "id=" + id);
    return out;
  }
  out.node_exists = true;
  std::set<std::string> seen;
  std::vector<std::string> stack;
  stack.push_back(id);
  while (!stack.empty()) {
    const std::string current = stack.back();
    stack.pop_back();
    for (const Edge137& edge : graph.edges) {
      const std::string& next =
          forward ? edge.to_id : edge.from_id;
      const std::string& anchor =
          forward ? edge.from_id : edge.to_id;
      if (anchor != current) continue;
      if (find_node137(graph, next) == nullptr) continue;
      if (seen.insert(next).second) stack.push_back(next);
    }
  }
  seen.erase(id);
  ids->assign(seen.begin(), seen.end());
  return out;
}

inline Query137 dependencies137(
    const Graph137& graph, const std::string& id,
    std::vector<std::string>* ids) {
  return closure137(graph, id, true, ids);
}
inline Query137 dependents137(const Graph137& graph,
                              const std::string& id,
                              std::vector<std::string>* ids) {
  return closure137(graph, id, false, ids);
}

// ---- Cycles ---------------------------------------

struct Cycle137 {
  std::vector<std::string> path;  // closed: back == front
  std::string text;               // "a -> b -> a"
};

struct Cycles137 {
  std::vector<Cycle137> cycles;
  bool truncated = false;  // cap hit, more may exist
};

// One named closed path per DFS back edge over
// existing nodes (id order, adjacency sorted),
// canonical-rotation deduped. Self-loops count.
inline Cycles137 cycles137(
    const Graph137& graph,
    std::size_t cap = kDefaultCycleCap137) {
  Cycles137 out;
  std::map<std::string, std::vector<std::string>> adjacency;
  for (const Edge137& edge : graph.edges) {
    if (find_node137(graph, edge.from_id) == nullptr ||
        find_node137(graph, edge.to_id) == nullptr)
      continue;
    std::vector<std::string>& targets = adjacency[edge.from_id];
    if (std::find(targets.begin(), targets.end(),
                  edge.to_id) == targets.end())
      targets.push_back(edge.to_id);
  }
  for (auto& entry : adjacency)
    std::sort(entry.second.begin(), entry.second.end());
  std::set<std::vector<std::string>> seen_cycles;
  enum class Mark { White, Gray, Black };
  std::map<std::string, Mark> marks;
  for (const auto& entry : graph.nodes)
    marks[entry.first] = Mark::White;
  struct Frame {
    std::string id;
    std::size_t next = 0;
  };
  for (const auto& entry : graph.nodes) {
    if (marks[entry.first] != Mark::White) continue;
    std::vector<Frame> stack;
    std::vector<std::string> path;
    Frame root;
    root.id = entry.first;
    stack.push_back(root);
    path.push_back(entry.first);
    marks[entry.first] = Mark::Gray;
    while (!stack.empty()) {
      Frame& frame = stack.back();
      const std::vector<std::string>& targets =
          adjacency[frame.id];
      if (frame.next >= targets.size()) {
        marks[frame.id] = Mark::Black;
        stack.pop_back();
        path.pop_back();
        continue;
      }
      const std::string target = targets[frame.next++];
      if (marks[target] == Mark::Gray) {
        // Back edge: cycle is the path slice from
        // target to here, closed by target.
        const auto at =
            std::find(path.begin(), path.end(), target);
        std::vector<std::string> ring(at, path.end());
        // Canonical rotation: smallest id first.
        const auto smallest =
            std::min_element(ring.begin(), ring.end());
        std::rotate(ring.begin(), smallest, ring.end());
        if (seen_cycles.insert(ring).second) {
          if (out.cycles.size() >= cap) {
            out.truncated = true;
            continue;
          }
          Cycle137 cycle;
          cycle.path = ring;
          cycle.path.push_back(ring.front());
          for (std::size_t i = 0; i < cycle.path.size(); ++i) {
            if (i > 0) cycle.text += " -> ";
            cycle.text += cycle.path[i];
          }
          out.cycles.push_back(cycle);
        }
      } else if (marks[target] == Mark::White) {
        marks[target] = Mark::Gray;
        Frame child;
        child.id = target;
        stack.push_back(child);
        path.push_back(target);
      }
    }
  }
  std::sort(out.cycles.begin(), out.cycles.end(),
            [](const Cycle137& a, const Cycle137& b) {
              return a.text < b.text;
            });
  return out;
}

// ---- Summary --------------------------------------

struct Summary137 {
  std::size_t nodes = 0;
  std::size_t edges = 0;
  std::size_t entry_nodes = 0;
  std::size_t orphans = 0;
  std::size_t dangling = 0;
  std::size_t cycles = 0;
  bool cycles_truncated = false;
};

inline Summary137 summarize137(const Graph137& graph) {
  Summary137 out;
  out.nodes = graph.nodes.size();
  out.edges = graph.edges.size();
  for (const NodeRow137& row : node_rows137(graph)) {
    if (row.node.entry) ++out.entry_nodes;
    if (row.orphan) ++out.orphans;
  }
  out.dangling = dangling_edges137(graph).size();
  const Cycles137 found = cycles137(graph);
  out.cycles = found.cycles.size();
  out.cycles_truncated = found.truncated;
  return out;
}

inline std::string describe137(const Graph137& graph) {
  const Summary137 summary = summarize137(graph);
  char buffer[512];
  std::snprintf(
      buffer, sizeof(buffer),
      "assetrefs137 nodes=%zu edges=%zu entry=%zu "
      "orphans=%zu dangling=%zu cycles=%zu%s "
      "registry=68 panel=0 mounted=1 "
      "edge_extraction=text_138_binary_NOT_DONE "
      "real_window=NOT_VERIFIED real_click=NOT_VERIFIED "
      "gpu=NOT_VERIFIED",
      summary.nodes, summary.edges, summary.entry_nodes,
      summary.orphans, summary.dangling, summary.cycles,
      summary.cycles_truncated ? "+truncated" : "");
  return buffer;
}

// ---- Transactions ---------------------------------

struct Receipt137 {
  std::string scope;  // add_node / remove_node /
                      // add_edge / remove_edge /
                      // set_entry / batch / sync
  std::size_t nodes_before = 0;
  std::size_t nodes_after = 0;
  std::size_t edges_before = 0;
  std::size_t edges_after = 0;
  // Edges left dangling by this transaction that
  // were not dangling before it.
  std::size_t newly_dangling = 0;
  bool edge_dangling = false;  // add_edge endpoint gap
  std::size_t sync_added = 0;
  std::size_t sync_removed = 0;
  std::size_t sync_kept = 0;
};

namespace detail {
inline std::string commit137(Graph137* graph,
                             Graph137 candidate,
                             const char* scope,
                             Receipt137* receipt) {
  const std::string error = validate_graph137(candidate);
  if (!error.empty())
    return err("CommitPostconditionRefused",
               std::string("scope=") + scope +
                   ":cause=" + error + ":unchanged=true");
  Receipt137 made;
  made.scope = scope;
  made.nodes_before = graph->nodes.size();
  made.nodes_after = candidate.nodes.size();
  made.edges_before = graph->edges.size();
  made.edges_after = candidate.edges.size();
  std::set<Edge137> was_dangling;
  for (const EdgeRow137& row : dangling_edges137(*graph))
    was_dangling.insert(row.edge);
  for (const EdgeRow137& row : dangling_edges137(candidate))
    if (was_dangling.count(row.edge) == 0)
      ++made.newly_dangling;
  *graph = std::move(candidate);
  if (receipt != nullptr) {
    const bool edge_dangling = receipt->edge_dangling;
    const std::size_t added = receipt->sync_added;
    const std::size_t removed = receipt->sync_removed;
    const std::size_t kept = receipt->sync_kept;
    *receipt = made;
    receipt->edge_dangling = edge_dangling;
    receipt->sync_added = added;
    receipt->sync_removed = removed;
    receipt->sync_kept = kept;
  }
  return "";
}
inline void sort_edges137(Graph137* graph) {
  std::sort(graph->edges.begin(), graph->edges.end());
}
}  // namespace detail

inline std::string add_node137(Graph137* graph,
                               const Node137& node,
                               Receipt137* receipt = nullptr) {
  if (graph == nullptr)
    return detail::err("NullGraph", "add_node");
  const std::string error = validate_node137(node);
  if (!error.empty()) return error + ":unchanged=true";
  if (find_node137(*graph, node.id) != nullptr)
    return detail::err("NodeIdDuplicate",
                       "id=" + node.id + ":unchanged=true");
  for (const auto& entry : graph->nodes)
    if (entry.second.path == node.path)
      return detail::err(
          "NodePathDuplicate",
          "path=" + node.path + ":held_by=" + entry.first +
              ":unchanged=true");
  Graph137 candidate = *graph;
  candidate.nodes[node.id] = node;
  return detail::commit137(graph, std::move(candidate),
                           "add_node", receipt);
}

// Removing a node keeps its edges: they stand as
// named dangling rows, counted in the receipt.
inline std::string remove_node137(
    Graph137* graph, const std::string& id,
    Receipt137* receipt = nullptr) {
  if (graph == nullptr)
    return detail::err("NullGraph", "remove_node");
  if (find_node137(*graph, id) == nullptr)
    return detail::err("NodeMissing",
                       "id=" + id + ":unchanged=true");
  Graph137 candidate = *graph;
  candidate.nodes.erase(id);
  return detail::commit137(graph, std::move(candidate),
                           "remove_node", receipt);
}

// Endpoints may be missing (dangling row, named
// in the receipt); an exact duplicate refuses.
inline std::string add_edge137(Graph137* graph,
                               const Edge137& edge,
                               Receipt137* receipt = nullptr) {
  if (graph == nullptr)
    return detail::err("NullGraph", "add_edge");
  const std::string error = validate_edge137(edge);
  if (!error.empty()) return error + ":unchanged=true";
  if (std::find(graph->edges.begin(), graph->edges.end(),
                edge) != graph->edges.end())
    return detail::err("EdgeDuplicate",
                       "from=" + edge.from_id +
                           ":to=" + edge.to_id +
                           ":unchanged=true");
  Graph137 candidate = *graph;
  candidate.edges.push_back(edge);
  detail::sort_edges137(&candidate);
  Receipt137 local;
  local.edge_dangling =
      find_node137(*graph, edge.from_id) == nullptr ||
      find_node137(*graph, edge.to_id) == nullptr;
  if (receipt == nullptr) receipt = &local;
  receipt->edge_dangling = local.edge_dangling;
  return detail::commit137(graph, std::move(candidate),
                           "add_edge", receipt);
}

inline std::string remove_edge137(
    Graph137* graph, const Edge137& edge,
    Receipt137* receipt = nullptr) {
  if (graph == nullptr)
    return detail::err("NullGraph", "remove_edge");
  Graph137 candidate = *graph;
  const auto it = std::find(candidate.edges.begin(),
                            candidate.edges.end(), edge);
  if (it == candidate.edges.end())
    return detail::err("EdgeMissing",
                       "from=" + edge.from_id +
                           ":to=" + edge.to_id +
                           ":unchanged=true");
  candidate.edges.erase(it);
  return detail::commit137(graph, std::move(candidate),
                           "remove_edge", receipt);
}

inline std::string set_entry137(
    Graph137* graph, const std::string& id, bool entry,
    const std::string& reason,
    Receipt137* receipt = nullptr) {
  if (graph == nullptr)
    return detail::err("NullGraph", "set_entry");
  const Node137* node = find_node137(*graph, id);
  if (node == nullptr)
    return detail::err("NodeMissing",
                       "id=" + id + ":unchanged=true");
  if (node->entry == entry &&
      node->entry_reason == (entry ? reason : ""))
    return detail::err("EntryUnchangedRefused",
                       "id=" + id + ":unchanged=true");
  Graph137 candidate = *graph;
  candidate.nodes[id].entry = entry;
  candidate.nodes[id].entry_reason = entry ? reason : "";
  const std::string error =
      validate_node137(candidate.nodes[id]);
  if (!error.empty()) return error + ":unchanged=true";
  return detail::commit137(graph, std::move(candidate),
                           "set_entry", receipt);
}

enum class OpKind137 {
  AddNode,
  RemoveNode,
  AddEdge,
  RemoveEdge,
  SetEntry,
};

struct Op137 {
  OpKind137 kind = OpKind137::AddNode;
  Node137 node;   // AddNode
  Edge137 edge;   // AddEdge / RemoveEdge
  std::string id; // RemoveNode / SetEntry
  bool entry = false;
  std::string entry_reason;
};

// All-or-nothing batch: operations apply to a
// candidate in order; the first named refusal
// leaves the graph byte-identical.
inline std::string batch137(Graph137* graph,
                            const std::vector<Op137>& ops,
                            Receipt137* receipt = nullptr) {
  if (graph == nullptr)
    return detail::err("NullGraph", "batch");
  if (ops.empty())
    return detail::err("EmptyBatchRefused", "unchanged=true");
  Graph137 candidate = *graph;
  for (std::size_t i = 0; i < ops.size(); ++i) {
    const Op137& op = ops[i];
    std::string error;
    switch (op.kind) {
      case OpKind137::AddNode:
        error = add_node137(&candidate, op.node);
        break;
      case OpKind137::RemoveNode:
        error = remove_node137(&candidate, op.id);
        break;
      case OpKind137::AddEdge:
        error = add_edge137(&candidate, op.edge);
        break;
      case OpKind137::RemoveEdge:
        error = remove_edge137(&candidate, op.edge);
        break;
      case OpKind137::SetEntry:
        error = set_entry137(&candidate, op.id, op.entry,
                             op.entry_reason);
        break;
    }
    if (!error.empty())
      return detail::err(
          "BatchRefused",
          "op=" + std::to_string(i) + ":cause=" + error);
  }
  return detail::commit137(graph, std::move(candidate),
                           "batch", receipt);
}

// Replace the node set (the EditorApp manifest
// sync), keeping every edge; edges whose endpoint
// left the set stand as dangling rows. Duplicate
// id/path or an invalid node refuses whole.
inline std::string sync_nodes137(
    Graph137* graph, const std::vector<Node137>& nodes,
    Receipt137* receipt = nullptr) {
  if (graph == nullptr)
    return detail::err("NullGraph", "sync_nodes");
  Graph137 candidate;
  candidate.edges = graph->edges;
  std::set<std::string> paths;
  for (const Node137& node : nodes) {
    const std::string error = validate_node137(node);
    if (!error.empty()) return error + ":unchanged=true";
    if (candidate.nodes.count(node.id) != 0)
      return detail::err("NodeIdDuplicate",
                         "id=" + node.id + ":unchanged=true");
    if (!paths.insert(node.path).second)
      return detail::err("NodePathDuplicate",
                         "path=" + node.path +
                             ":unchanged=true");
    candidate.nodes[node.id] = node;
  }
  Receipt137 local;
  for (const auto& entry : candidate.nodes)
    if (graph->nodes.count(entry.first) == 0)
      ++local.sync_added;
    else
      ++local.sync_kept;
  for (const auto& entry : graph->nodes)
    if (candidate.nodes.count(entry.first) == 0)
      ++local.sync_removed;
  if (receipt == nullptr) receipt = &local;
  receipt->sync_added = local.sync_added;
  receipt->sync_removed = local.sync_removed;
  receipt->sync_kept = local.sync_kept;
  return detail::commit137(graph, std::move(candidate),
                           "sync", receipt);
}

// ---- Strict serialization -------------------------
// Canonical text, one row per line:
//   shuttleforge-assetrefs137 v1
//   node <id> <kind> <entry 0|1> <path> <reason|->
//   edge <from> <to> <relation> <source_location>
//   end <node_count> <edge_count>
// Fields are percent-escaped (bytes outside
// [A-Za-z0-9._/-] become %XX uppercase); node
// lines sort by id, edge lines by the edge order.
// parse137 is the exact inverse and refuses
// anything non-canonical by name.

namespace detail {
inline bool field_safe137(unsigned char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
         (c >= '0' && c <= '9') || c == '.' || c == '_' ||
         c == '-' || c == '/';
}
inline std::string escape137(const std::string& field) {
  static const char* kHex = "0123456789ABCDEF";
  std::string out;
  for (char ch : field) {
    const unsigned char c = static_cast<unsigned char>(ch);
    if (field_safe137(c)) {
      out += ch;
    } else {
      out += '%';
      out += kHex[c >> 4];
      out += kHex[c & 0xf];
    }
  }
  return out;
}
inline bool unescape137(const std::string& field,
                        std::string* out) {
  out->clear();
  for (std::size_t i = 0; i < field.size(); ++i) {
    const char c = field[i];
    if (c == '%') {
      if (i + 2 >= field.size()) return false;
      const auto hex_value = [](char h) -> int {
        if (h >= '0' && h <= '9') return h - '0';
        if (h >= 'A' && h <= 'F') return h - 'A' + 10;
        return -1;
      };
      const int hi = hex_value(field[i + 1]);
      const int lo = hex_value(field[i + 2]);
      if (hi < 0 || lo < 0) return false;
      const unsigned char byte =
          static_cast<unsigned char>((hi << 4) | lo);
      // Canonical: safe bytes are never escaped.
      if (field_safe137(byte)) return false;
      out->push_back(static_cast<char>(byte));
      i += 2;
    } else {
      if (!field_safe137(static_cast<unsigned char>(c)))
        return false;
      out->push_back(c);
    }
  }
  return true;
}
inline std::vector<std::string> split137(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t start = 0;
  while (start <= line.size()) {
    const std::size_t space = line.find(' ', start);
    if (space == std::string::npos) {
      fields.push_back(line.substr(start));
      break;
    }
    fields.push_back(line.substr(start, space - start));
    start = space + 1;
  }
  return fields;
}
inline bool parse_count137(const std::string& field,
                           std::size_t* out) {
  if (field.empty() || field.size() > 10) return false;
  if (field.size() > 1 && field.front() == '0') return false;
  std::size_t value = 0;
  for (char c : field) {
    if (c < '0' || c > '9') return false;
    value = value * 10 + static_cast<std::size_t>(c - '0');
  }
  *out = value;
  return true;
}
}  // namespace detail

inline std::string serialize137(const Graph137& graph,
                                std::string* out) {
  if (out == nullptr)
    return detail::err("NullOutput", "serialize");
  const std::string error = validate_graph137(graph);
  if (!error.empty()) return error;
  std::string text = "shuttleforge-assetrefs137 v1\n";
  for (const auto& entry : graph.nodes) {
    const Node137& node = entry.second;
    text += "node " + detail::escape137(node.id) + " " +
            node.kind + (node.entry ? " 1 " : " 0 ") +
            detail::escape137(node.path) + " " +
            (node.entry ? detail::escape137(node.entry_reason)
                        : std::string("-")) +
            "\n";
  }
  for (const Edge137& edge : graph.edges) {
    text += "edge " + detail::escape137(edge.from_id) + " " +
            detail::escape137(edge.to_id) + " " +
            edge.relation + " " +
            detail::escape137(edge.source_location) + "\n";
  }
  text += "end " + std::to_string(graph.nodes.size()) + " " +
          std::to_string(graph.edges.size()) + "\n";
  *out = text;
  return "";
}

// Transactional: *out is untouched on any refusal.
inline std::string parse137(const std::string& text,
                            Graph137* out) {
  if (out == nullptr)
    return detail::err("NullOutput", "parse");
  if (text.empty() || text.back() != '\n' ||
      text.find('\r') != std::string::npos ||
      text.find('\t') != std::string::npos)
    return detail::err("ParseShapeRefused",
                       "expected=lf_lines_final_newline");
  std::vector<std::string> lines;
  std::size_t start = 0;
  while (start < text.size()) {
    const std::size_t newline = text.find('\n', start);
    lines.push_back(text.substr(start, newline - start));
    start = newline + 1;
  }
  if (lines.size() < 2 ||
      lines[0] != "shuttleforge-assetrefs137 v1")
    return detail::err("ParseHeaderRefused",
                       "expected=shuttleforge-assetrefs137_v1");
  Graph137 candidate;
  bool saw_edge = false;
  bool saw_end = false;
  std::string last_node_id;
  for (std::size_t i = 1; i < lines.size(); ++i) {
    const std::string& line = lines[i];
    const std::string at = "line=" + std::to_string(i + 1);
    if (line.empty())
      return detail::err("ParseBlankLineRefused", at);
    if (saw_end)
      return detail::err("ParseTrailingContentRefused", at);
    const std::vector<std::string> fields =
        detail::split137(line);
    for (const std::string& field : fields)
      if (field.empty())
        return detail::err("ParseFieldSpacingRefused", at);
    if (fields[0] == "node") {
      if (saw_edge)
        return detail::err("ParseNodeAfterEdgeRefused", at);
      if (fields.size() != 6)
        return detail::err("ParseNodeFieldCountRefused", at);
      Node137 node;
      if (!detail::unescape137(fields[1], &node.id) ||
          !detail::unescape137(fields[4], &node.path))
        return detail::err("ParseEscapeRefused", at);
      node.kind = fields[2];
      if (fields[3] != "0" && fields[3] != "1")
        return detail::err("ParseEntryFlagRefused", at);
      node.entry = fields[3] == "1";
      if (node.entry) {
        if (fields[5] == "-" ||
            !detail::unescape137(fields[5],
                                 &node.entry_reason))
          return detail::err("ParseEntryReasonRefused", at);
      } else if (fields[5] != "-") {
        return detail::err("ParseEntryReasonRefused", at);
      }
      if (!last_node_id.empty() && !(last_node_id < node.id))
        return detail::err("ParseNodeOrderRefused",
                           at + ":id=" + node.id);
      last_node_id = node.id;
      const std::string error = add_node137(&candidate, node);
      if (!error.empty())
        return detail::err("ParseNodeRefused",
                           at + ":cause=" + error);
    } else if (fields[0] == "edge") {
      saw_edge = true;
      if (fields.size() != 5)
        return detail::err("ParseEdgeFieldCountRefused", at);
      Edge137 edge;
      if (!detail::unescape137(fields[1], &edge.from_id) ||
          !detail::unescape137(fields[2], &edge.to_id) ||
          !detail::unescape137(fields[4],
                               &edge.source_location))
        return detail::err("ParseEscapeRefused", at);
      edge.relation = fields[3];
      if (!candidate.edges.empty() &&
          !(candidate.edges.back() < edge))
        return detail::err("ParseEdgeOrderRefused",
                           at + ":from=" + edge.from_id +
                               ":to=" + edge.to_id);
      const std::string error = validate_edge137(edge);
      if (!error.empty())
        return detail::err("ParseEdgeRefused",
                           at + ":cause=" + error);
      candidate.edges.push_back(edge);
    } else if (fields[0] == "end") {
      if (fields.size() != 3)
        return detail::err("ParseEndFieldCountRefused", at);
      std::size_t node_count = 0;
      std::size_t edge_count = 0;
      if (!detail::parse_count137(fields[1], &node_count) ||
          !detail::parse_count137(fields[2], &edge_count))
        return detail::err("ParseEndCountRefused", at);
      if (node_count != candidate.nodes.size() ||
          edge_count != candidate.edges.size())
        return detail::err(
            "ParseCountMismatchRefused",
            at + ":declared=" + fields[1] + "/" + fields[2] +
                ":actual=" +
                std::to_string(candidate.nodes.size()) + "/" +
                std::to_string(candidate.edges.size()));
      saw_end = true;
    } else {
      return detail::err("ParseUnknownLineRefused",
                         at + ":head=" + fields[0]);
    }
  }
  if (!saw_end)
    return detail::err("ParseMissingEndRefused",
                       "lines=" + std::to_string(lines.size()));
  const std::string error = validate_graph137(candidate);
  if (!error.empty())
    return detail::err("ParseGraphRefused", "cause=" + error);
  *out = std::move(candidate);
  return "";
}

// ---- Section render -------------------------------
// Drawn inside the existing Content Browser
// window (no Begin/End here), under the entry
// table. English copy, matching the panel.

struct SectionState137 {
  Graph137 graph;
  std::string selected_id;  // "" = none
  std::string last_error;
  std::string last_status;
};

struct RowProbe137 {
  std::string id;
  float select_x0 = 0.0f;
  float select_y0 = 0.0f;
  float select_x1 = 0.0f;
  float select_y1 = 0.0f;
};

struct Probe137 {
  bool drawn = false;
  std::vector<RowProbe137> rows;
  std::string title;
  std::string footer;
};

struct SectionResult137 {
  std::string error;
  std::size_t nodes_shown = 0;
  std::size_t orphans_shown = 0;
  std::size_t cycles_shown = 0;
  std::size_t dangling_shown = 0;
  bool selected_this_frame = false;
};

namespace detail {
inline void record_rect137(float* x0, float* y0, float* x1,
                           float* y1) {
  const ImVec2 rect_min = ImGui::GetItemRectMin();
  const ImVec2 rect_max = ImGui::GetItemRectMax();
  *x0 = rect_min.x;
  *y0 = rect_min.y;
  *x1 = rect_max.x;
  *y1 = rect_max.y;
}
}  // namespace detail

inline SectionResult137 render_section137(
    SectionState137* state, Probe137* probe = nullptr) {
  SectionResult137 result;
  Probe137 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe137();
  if (state == nullptr) {
    result.error = detail::err("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Asset references";
  ImGui::PushTextWrapPos(0.0f);
  const Graph137& graph = state->graph;
  const Summary137 summary = summarize137(graph);
  ImGui::Separator();
  ImGui::TextUnformatted("Asset references");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(%zu assets, %zu references, %zu orphans, "
      "%zu dangling, %zu cycles; real window "
      "NOT_VERIFIED)",
      summary.nodes, summary.edges, summary.orphans,
      summary.dangling, summary.cycles);
  if (graph.nodes.empty()) {
    ImGui::TextDisabled(
        "No registered assets yet -- the reference "
        "graph is empty");
  } else if (graph.edges.empty()) {
    ImGui::TextDisabled(
        "No references recorded yet -- text-file "
        "extraction runs on asset scan (138th "
        "cut), nothing is invented");
  }
  const std::vector<NodeRow137> rows = node_rows137(graph);
  std::size_t shown = 0;
  for (const NodeRow137& row : rows) {
    if (shown >= kSectionRowCap137) break;
    ++shown;
    ImGui::PushID(row.node.id.c_str());
    std::string text = "  " + row.node.path + " [" +
                       row.node.kind + "] in=" +
                       std::to_string(row.in_count) +
                       " out=" + std::to_string(row.out_count);
    if (row.node.entry)
      text += " entry(" + row.node.entry_reason + ")";
    if (row.orphan) text += " ORPHAN";
    if (row.orphan) {
      ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.4f, 1.0f),
                         "%s", text.c_str());
    } else {
      ImGui::TextUnformatted(text.c_str());
    }
    ImGui::SameLine();
    const bool clicked = ImGui::SmallButton("Refs");
    RowProbe137 row_probe;
    row_probe.id = row.node.id;
    detail::record_rect137(&row_probe.select_x0,
                           &row_probe.select_y0,
                           &row_probe.select_x1,
                           &row_probe.select_y1);
    probe->rows.push_back(row_probe);
    if (clicked) {
      state->selected_id = row.node.id;
      state->last_error.clear();
      state->last_status = "Selected " + row.node.path;
      result.selected_this_frame = true;
    }
    ImGui::PopID();
  }
  result.nodes_shown = shown;
  if (rows.size() > shown)
    ImGui::TextDisabled("  +%zu more assets (counts above "
                        "stay exact)",
                        rows.size() - shown);
  if (!state->selected_id.empty()) {
    const Node137* selected =
        find_node137(graph, state->selected_id);
    if (selected == nullptr) {
      ImGui::TextColored(
          ImVec4(1.0f, 0.45f, 0.45f, 1.0f),
          "Selected asset %s is no longer registered "
          "(dangling selection)",
          state->selected_id.c_str());
    } else {
      ImGui::Text("References for %s [%s]",
                  selected->path.c_str(),
                  selected->kind.c_str());
      const Query137 in = in_edges137(graph, selected->id);
      ImGui::TextDisabled("  referenced by (%zu):",
                          in.rows.size());
      std::size_t in_shown = 0;
      for (const EdgeRow137& row : in.rows) {
        if (in_shown >= kSectionRowCap137) break;
        ++in_shown;
        const std::string text =
            "    " + edge_text137(row);
        if (row.dangling()) {
          ImGui::TextColored(
              ImVec4(1.0f, 0.75f, 0.4f, 1.0f), "%s",
              text.c_str());
        } else {
          ImGui::TextUnformatted(text.c_str());
        }
      }
      const Query137 out = out_edges137(graph, selected->id);
      ImGui::TextDisabled("  references (%zu):",
                          out.rows.size());
      std::size_t out_shown = 0;
      for (const EdgeRow137& row : out.rows) {
        if (out_shown >= kSectionRowCap137) break;
        ++out_shown;
        const std::string text =
            "    " + edge_text137(row);
        if (row.dangling()) {
          ImGui::TextColored(
              ImVec4(1.0f, 0.75f, 0.4f, 1.0f), "%s",
              text.c_str());
        } else {
          ImGui::TextUnformatted(text.c_str());
        }
      }
    }
  }
  const std::vector<Node137> orphan_list = orphans137(graph);
  if (!orphan_list.empty()) {
    ImGui::TextDisabled(
        "Orphan assets (no referrer, not entry):");
    for (const Node137& node : orphan_list) {
      if (result.orphans_shown >= kSectionRowCap137) break;
      ++result.orphans_shown;
      ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.4f, 1.0f),
                         "  orphan %s [%s]",
                         node.path.c_str(),
                         node.kind.c_str());
    }
  }
  const Cycles137 found = cycles137(graph);
  if (!found.cycles.empty()) {
    ImGui::TextDisabled("Reference cycles:");
    for (const Cycle137& cycle : found.cycles) {
      if (result.cycles_shown >= kSectionRowCap137) break;
      ++result.cycles_shown;
      ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.45f, 1.0f),
                         "  cycle %s", cycle.text.c_str());
    }
    if (found.truncated)
      ImGui::TextDisabled(
          "  cycle list truncated at cap %zu",
          kDefaultCycleCap137);
  }
  const std::vector<EdgeRow137> dangling =
      dangling_edges137(graph);
  if (!dangling.empty()) {
    ImGui::TextDisabled("Dangling references (kept, "
                        "named):");
    for (const EdgeRow137& row : dangling) {
      if (result.dangling_shown >= kSectionRowCap137) break;
      ++result.dangling_shown;
      ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.4f, 1.0f),
                         "  %s", edge_text137(row).c_str());
    }
  }
  if (!state->last_error.empty())
    ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.45f, 1.0f),
                       "%s", state->last_error.c_str());
  if (!state->last_status.empty())
    ImGui::TextDisabled("%s", state->last_status.c_str());
  probe->footer = describe137(graph);
  ImGui::TextDisabled("%s", probe->footer.c_str());
  ImGui::PopTextWrapPos();
  return result;
}

}  // namespace wf::editor::assetrefs137
