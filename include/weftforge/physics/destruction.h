#pragma once

// Shuttleforge destruction / fracture, CPU reference layer
// (2026-12-25, clean-room generic algorithms only).
//
// Structural integrity graph: nodes (mass, anchored to
// ground or not, health) joined by links (load capacity,
// accumulated damage). Load propagates through a BFS
// support tree rooted at anchored nodes; a link carrying
// more than its remaining capacity breaks, support is
// recomputed, and the cascade repeats -- each round breaks
// at least one link or drops at least one component, so it
// always terminates in bounded rounds. Components with no
// path to an anchor are reported falling.
//
// Fracture is PRE-FRACTURED only: chunks are authored (or
// assigned Voronoi-style to seed points) ahead of time and
// detach as rigid-body descriptions when their connecting
// links are gone. This is NOT realtime mesh cutting, has
// no rendering, and is not wired into the rigid solver;
// RigidChunkDesc is the hand-off interface for that solver.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <optional>
#include <queue>
#include <unordered_map>
#include <utility>
#include <vector>

#include "weftforge/core/math.h"

namespace wf::physics {

enum class DestructionError : std::uint8_t {
  None = 0,
  DuplicateNode,
  UnknownNode,
  DuplicateLink,
  SelfLink,
  InvalidNode,    // mass <= 0 / health outside (0,1] / NaN pos
  InvalidLink,    // capacity <= 0
  InvalidImpact,  // energy < 0 / radius <= 0 / NaN
  InvalidDamage,  // amount < 0 / NaN
  NodeGone,       // damaging an already broken/fallen node
};

enum class NodeStage : std::uint8_t {
  Intact = 0,   // health > 2/3
  Cracked = 1,  // 0 < health <= 2/3
  Broken = 2,   // health <= 0, removed from structure
  Fallen = 3,   // lost support, dropped as debris
};

struct StructureNode {
  std::uint32_t id = 0;
  Vec3 position{};
  float mass_kg = 1.0f;
  bool anchored = false;  // fixed to ground/foundation
  float health = 1.0f;    // (0,1] at build
};

struct StructureLink {
  std::uint32_t a = 0;
  std::uint32_t b = 0;
  float capacity_n = 1000.0f;  // max carried load, newtons
};

// Pre-fractured chunk: a set of nodes authored to detach
// together. half_extents is the authored collider box.
struct FractureChunk {
  std::uint32_t id = 0;
  std::vector<std::uint32_t> node_ids;
  Vec3 half_extents{0.25f, 0.25f, 0.25f};
};

// Hand-off to the rigid-body solver when a chunk detaches.
struct RigidChunkDesc {
  std::uint32_t chunk_id = 0;
  Vec3 centroid{};
  Vec3 half_extents{};
  float mass_kg = 0.0f;
  Vec3 initial_velocity{};
};

enum class DestructionEventKind : std::uint8_t {
  LinkBroken = 0,       // overload or damage; a/b set
  NodeCracked = 1,      // stage Intact -> Cracked
  NodeBroken = 2,       // health reached 0
  ComponentFalling = 3, // node_ids = dropped component
  ChunkDetached = 4,    // chunk_id + desc valid
};

struct DestructionEvent {
  DestructionEventKind kind = DestructionEventKind::LinkBroken;
  std::uint32_t a = 0;
  std::uint32_t b = 0;
  std::uint32_t chunk_id = 0;
  std::vector<std::uint32_t> node_ids;
  RigidChunkDesc desc{};
};

struct ImpactResult {
  DestructionError error = DestructionError::None;
  std::vector<DestructionEvent> events;
  int cascade_rounds = 0;  // bounded; see header comment
};

class StructureGraph {
 public:
  static constexpr float kGravity = 9.81f;

  DestructionError add_node(const StructureNode& n) {
    if (!(n.mass_kg > 0.0f) || !std::isfinite(n.mass_kg) ||
        !(n.health > 0.0f) || n.health > 1.0f ||
        !std::isfinite(n.position.x) ||
        !std::isfinite(n.position.y) ||
        !std::isfinite(n.position.z))
      return DestructionError::InvalidNode;
    if (index_.count(n.id)) return DestructionError::DuplicateNode;
    index_[n.id] = nodes_.size();
    nodes_.push_back(NodeState{n, NodeStage::Intact, false});
    if (n.health <= 2.0f / 3.0f)
      nodes_.back().stage = NodeStage::Cracked;
    return DestructionError::None;
  }

  DestructionError add_link(const StructureLink& l) {
    if (l.a == l.b) return DestructionError::SelfLink;
    if (!index_.count(l.a) || !index_.count(l.b))
      return DestructionError::UnknownNode;
    if (!(l.capacity_n > 0.0f) || !std::isfinite(l.capacity_n))
      return DestructionError::InvalidLink;
    for (const auto& e : links_)
      if ((e.link.a == l.a && e.link.b == l.b) ||
          (e.link.a == l.b && e.link.b == l.a))
        return DestructionError::DuplicateLink;
    links_.push_back(LinkState{l, 0.0f, false, 0.0f});
    return DestructionError::None;
  }

  DestructionError add_chunk(const FractureChunk& c) {
    if (c.node_ids.empty()) return DestructionError::InvalidNode;
    for (std::uint32_t id : c.node_ids)
      if (!index_.count(id)) return DestructionError::UnknownNode;
    for (const auto& e : chunks_)
      if (e.chunk.id == c.id) return DestructionError::DuplicateNode;
    chunks_.push_back(ChunkState{c, false});
    return DestructionError::None;
  }

  // Voronoi-style pre-fracture assignment: every live node
  // joins the chunk of its nearest seed point (ties to the
  // lowest seed index). Authoring-time helper only; the
  // resulting chunks are ordinary pre-fractured chunks.
  DestructionError prefracture_by_seeds(
      const std::vector<Vec3>& seeds, float half_extent) {
    if (seeds.empty() || !(half_extent > 0.0f))
      return DestructionError::InvalidImpact;
    std::vector<FractureChunk> made(seeds.size());
    for (std::size_t i = 0; i < seeds.size(); ++i) {
      made[i].id = static_cast<std::uint32_t>(i);
      made[i].half_extents = {half_extent, half_extent, half_extent};
    }
    for (const auto& ns : nodes_) {
      std::size_t best = 0;
      float best_d = std::numeric_limits<float>::max();
      for (std::size_t i = 0; i < seeds.size(); ++i) {
        float d = (ns.node.position - seeds[i]).dot(
            ns.node.position - seeds[i]);
        if (d < best_d) { best_d = d; best = i; }
      }
      made[best].node_ids.push_back(ns.node.id);
    }
    for (auto& c : made)
      if (!c.node_ids.empty()) {
        DestructionError e = add_chunk(c);
        if (e != DestructionError::None) return e;
      }
    return DestructionError::None;
  }

  std::optional<NodeStage> stage_of(std::uint32_t id) const {
    auto it = index_.find(id);
    if (it == index_.end()) return std::nullopt;
    return nodes_[it->second].stage;
  }
  bool link_broken(std::uint32_t a, std::uint32_t b) const {
    for (const auto& e : links_)
      if ((e.link.a == a && e.link.b == b) ||
          (e.link.a == b && e.link.b == a))
        return e.broken;
    return false;
  }
  // Load carried in the most recent evaluation (newtons).
  float link_load_n(std::uint32_t a, std::uint32_t b) const {
    for (const auto& e : links_)
      if ((e.link.a == a && e.link.b == b) ||
          (e.link.a == b && e.link.b == a))
        return e.load_n;
    return 0.0f;
  }
  std::size_t standing_nodes() const {
    std::size_t n = 0;
    for (const auto& ns : nodes_)
      if (ns.stage == NodeStage::Intact ||
          ns.stage == NodeStage::Cracked)
        ++n;
    return n;
  }

  // Direct damage to one node; health <= 0 breaks it and
  // re-evaluates support (cascade included in events).
  ImpactResult apply_damage(std::uint32_t id, float amount) {
    ImpactResult r;
    if (!(amount >= 0.0f) || !std::isfinite(amount)) {
      r.error = DestructionError::InvalidDamage;
      return r;
    }
    auto it = index_.find(id);
    if (it == index_.end()) {
      r.error = DestructionError::UnknownNode;
      return r;
    }
    NodeState& ns = nodes_[it->second];
    if (ns.stage == NodeStage::Broken ||
        ns.stage == NodeStage::Fallen) {
      r.error = DestructionError::NodeGone;
      return r;
    }
    damage_node(it->second, amount, r.events);
    evaluate(r, Vec3{});
    return r;
  }

  // Impact at a point: energy (joules, game scale) spreads
  // to nodes inside radius with linear falloff; each node
  // takes damage energy_share / (mass * kDamageScale), and
  // links with both ends inside take damage against their
  // capacity. direction seeds detached-chunk velocity.
  ImpactResult apply_impact(Vec3 point, float energy_j,
                            float radius_m, Vec3 direction) {
    ImpactResult r;
    if (!(energy_j >= 0.0f) || !std::isfinite(energy_j) ||
        !(radius_m > 0.0f) || !std::isfinite(point.x) ||
        !std::isfinite(point.y) || !std::isfinite(point.z)) {
      r.error = DestructionError::InvalidImpact;
      return r;
    }
    // Deterministic order: ascending node id.
    std::vector<std::size_t> order(nodes_.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::sort(order.begin(), order.end(), [&](std::size_t x,
                                               std::size_t y) {
      return nodes_[x].node.id < nodes_[y].node.id;
    });
    for (std::size_t i : order) {
      NodeState& ns = nodes_[i];
      if (ns.stage == NodeStage::Broken ||
          ns.stage == NodeStage::Fallen)
        continue;
      float d = (ns.node.position - point).length();
      if (d >= radius_m) continue;
      float falloff = 1.0f - d / radius_m;
      float dmg = energy_j * falloff /
                  (ns.node.mass_kg * kDamageJoulesPerKg);
      if (dmg > 0.0f) damage_node(i, dmg, r.events);
    }
    for (auto& e : links_) {
      if (e.broken) continue;
      const Vec3 pa = nodes_[index_[e.link.a]].node.position;
      const Vec3 pb = nodes_[index_[e.link.b]].node.position;
      Vec3 mid{(pa.x + pb.x) * 0.5f, (pa.y + pb.y) * 0.5f,
               (pa.z + pb.z) * 0.5f};
      float d = (mid - point).length();
      if (d >= radius_m) continue;
      float falloff = 1.0f - d / radius_m;
      e.damage += energy_j * falloff / e.link.capacity_n *
                  kLinkDamageScale;
      if (e.damage >= 1.0f) break_link(e, r.events);
    }
    Vec3 dir = direction.normalized();
    evaluate(r, dir * std::min(8.0f, energy_j * 0.01f));
    return r;
  }

  // Re-run support/load evaluation without new damage
  // (e.g. after authoring, or a support was removed).
  ImpactResult evaluate_now() {
    ImpactResult r;
    evaluate(r, Vec3{});
    return r;
  }

  std::uint64_t state_hash() const {
    std::uint64_t h = 1469598103934665603ull;
    auto mix = [&h](std::uint64_t v) {
      for (int i = 0; i < 8; ++i) {
        h ^= (v >> (i * 8)) & 0xffu;
        h *= 1099511628211ull;
      }
    };
    std::vector<const NodeState*> ns;
    for (const auto& n : nodes_) ns.push_back(&n);
    std::sort(ns.begin(), ns.end(), [](const NodeState* x,
                                       const NodeState* y) {
      return x->node.id < y->node.id;
    });
    for (const NodeState* n : ns) {
      mix(n->node.id);
      mix(static_cast<std::uint64_t>(n->stage));
      std::uint32_t bits;
      float health = n->node.health;
      std::memcpy(&bits, &health, 4);
      mix(bits);
    }
    for (const auto& e : links_) {
      mix(e.link.a);
      mix(e.link.b);
      mix(e.broken ? 1u : 0u);
    }
    for (const auto& c : chunks_) {
      mix(c.chunk.id);
      mix(c.detached ? 1u : 0u);
    }
    return h;
  }

 private:
  static constexpr float kDamageJoulesPerKg = 400.0f;
  static constexpr float kLinkDamageScale = 2.0f;

  struct NodeState {
    StructureNode node;
    NodeStage stage;
    bool falling_reported;
  };
  struct LinkState {
    StructureLink link;
    float damage;   // [0,1); >=1 breaks
    bool broken;
    float load_n;   // last evaluation
  };
  struct ChunkState {
    FractureChunk chunk;
    bool detached;
  };

  bool alive(std::size_t i) const {
    return nodes_[i].stage == NodeStage::Intact ||
           nodes_[i].stage == NodeStage::Cracked;
  }

  void damage_node(std::size_t i, float amount,
                   std::vector<DestructionEvent>& events) {
    NodeState& ns = nodes_[i];
    if (!alive(i)) return;
    NodeStage before = ns.stage;
    ns.node.health -= amount;
    if (ns.node.health <= 0.0f) {
      ns.node.health = 0.0f;
      ns.stage = NodeStage::Broken;
      DestructionEvent ev;
      ev.kind = DestructionEventKind::NodeBroken;
      ev.a = ns.node.id;
      events.push_back(ev);
      for (auto& e : links_)
        if (!e.broken &&
            (e.link.a == ns.node.id || e.link.b == ns.node.id))
          break_link(e, events);
    } else if (ns.node.health <= 2.0f / 3.0f &&
               before == NodeStage::Intact) {
      ns.stage = NodeStage::Cracked;
      DestructionEvent ev;
      ev.kind = DestructionEventKind::NodeCracked;
      ev.a = ns.node.id;
      events.push_back(ev);
    }
  }

  void break_link(LinkState& e,
                  std::vector<DestructionEvent>& events) {
    if (e.broken) return;
    e.broken = true;
    e.load_n = 0.0f;
    DestructionEvent ev;
    ev.kind = DestructionEventKind::LinkBroken;
    ev.a = e.link.a;
    ev.b = e.link.b;
    events.push_back(ev);
  }

  // Support + load cascade. Each round: BFS from anchors
  // over unbroken links between live nodes; live nodes not
  // reached fall (grouped by component). Then subtree
  // weights accumulate into parent links; the most
  // overloaded link (load > capacity*(1-damage)) breaks
  // and the round repeats. Terminates: every round either
  // finishes, drops >=1 node, or breaks >=1 link.
  void evaluate(ImpactResult& r, Vec3 detach_velocity) {
    const std::size_t n = nodes_.size();
    const std::size_t bound = n + links_.size() + 2;
    for (std::size_t round = 0; round < bound; ++round) {
      r.cascade_rounds = static_cast<int>(round) + 1;
      // Adjacency over unbroken links, deterministic order.
      std::vector<std::vector<std::pair<std::size_t, std::size_t>>>
          adj(n);
      for (std::size_t li = 0; li < links_.size(); ++li) {
        const LinkState& e = links_[li];
        if (e.broken) continue;
        std::size_t ia = index_[e.link.a];
        std::size_t ib = index_[e.link.b];
        if (!alive(ia) || !alive(ib)) continue;
        adj[ia].push_back({ib, li});
        adj[ib].push_back({ia, li});
      }
      for (auto& v : adj)
        std::sort(v.begin(), v.end(),
                  [&](const auto& x, const auto& y) {
                    return nodes_[x.first].node.id <
                           nodes_[y.first].node.id;
                  });

      // BFS support tree from anchored live nodes.
      std::vector<int> parent(n, -2);       // -2 unreached
      std::vector<int> parent_link(n, -1);
      std::vector<std::size_t> bfs;
      std::queue<std::size_t> q;
      std::vector<std::size_t> anchors;
      for (std::size_t i = 0; i < n; ++i)
        if (alive(i) && nodes_[i].node.anchored) anchors.push_back(i);
      std::sort(anchors.begin(), anchors.end(),
                [&](std::size_t x, std::size_t y) {
                  return nodes_[x].node.id < nodes_[y].node.id;
                });
      for (std::size_t i : anchors) {
        parent[i] = -1;
        q.push(i);
      }
      while (!q.empty()) {
        std::size_t u = q.front();
        q.pop();
        bfs.push_back(u);
        for (auto [v, li] : adj[u])
          if (parent[v] == -2) {
            parent[v] = static_cast<int>(u);
            parent_link[v] = static_cast<int>(li);
            q.push(v);
          }
      }

      // Unsupported live nodes fall, grouped by component.
      bool dropped = false;
      std::vector<bool> seen(n, false);
      for (std::size_t i = 0; i < n; ++i) {
        if (!alive(i) || parent[i] != -2 || seen[i]) continue;
        std::vector<std::uint32_t> comp;
        std::queue<std::size_t> cq;
        cq.push(i);
        seen[i] = true;
        while (!cq.empty()) {
          std::size_t u = cq.front();
          cq.pop();
          comp.push_back(nodes_[u].node.id);
          nodes_[u].stage = NodeStage::Fallen;
          for (auto [v, li] : adj[u]) {
            (void)li;
            if (!seen[v] && alive(v) && parent[v] == -2) {
              seen[v] = true;
              cq.push(v);
            }
          }
        }
        std::sort(comp.begin(), comp.end());
        DestructionEvent ev;
        ev.kind = DestructionEventKind::ComponentFalling;
        ev.node_ids = comp;
        r.events.push_back(ev);
        dropped = true;
      }
      if (dropped) {
        detach_chunks(r, detach_velocity);
        continue;  // loads changed; recompute
      }

      // Subtree weight accumulation into parent links.
      for (auto& e : links_) e.load_n = 0.0f;
      std::vector<float> subtree(n, 0.0f);
      for (std::size_t i = 0; i < n; ++i)
        if (parent[i] != -2)
          subtree[i] = nodes_[i].node.mass_kg * kGravity;
      for (auto it = bfs.rbegin(); it != bfs.rend(); ++it) {
        std::size_t u = *it;
        if (parent[u] >= 0) {
          links_[parent_link[u]].load_n += subtree[u];
          subtree[parent[u]] += subtree[u];
        }
      }
      // Most overloaded link breaks (tie: lowest a,b ids).
      LinkState* worst = nullptr;
      float worst_ratio = 1.0f;
      for (auto& e : links_) {
        if (e.broken || e.load_n <= 0.0f) continue;
        float cap = e.link.capacity_n * (1.0f - e.damage);
        float ratio = cap > 0.0f ? e.load_n / cap
                                 : std::numeric_limits<float>::max();
        if (ratio > worst_ratio ||
            (worst && ratio == worst_ratio &&
             (e.link.a < worst->link.a ||
              (e.link.a == worst->link.a &&
               e.link.b < worst->link.b)))) {
          worst_ratio = ratio;
          worst = &e;
        }
      }
      if (!worst) {
        detach_chunks(r, detach_velocity);
        return;  // stable
      }
      break_link(*worst, r.events);
    }
    detach_chunks(r, detach_velocity);
  }

  // A chunk detaches when none of its live nodes remain
  // standing in the structure (all broken/fallen) -- it
  // leaves as one rigid description. Chunks whose nodes
  // partly stand stay attached (pre-fracture authoring
  // decides granularity; no realtime re-cutting).
  void detach_chunks(ImpactResult& r, Vec3 velocity) {
    for (auto& cs : chunks_) {
      if (cs.detached) continue;
      bool any_standing = false;
      bool any_gone = false;
      Vec3 centroid{};
      float mass = 0.0f;
      for (std::uint32_t id : cs.chunk.node_ids) {
        const NodeState& ns = nodes_[index_[id]];
        if (ns.stage == NodeStage::Intact ||
            ns.stage == NodeStage::Cracked)
          any_standing = true;
        else
          any_gone = true;
        centroid = centroid + ns.node.position * ns.node.mass_kg;
        mass += ns.node.mass_kg;
      }
      if (any_standing || !any_gone || mass <= 0.0f) continue;
      cs.detached = true;
      DestructionEvent ev;
      ev.kind = DestructionEventKind::ChunkDetached;
      ev.chunk_id = cs.chunk.id;
      ev.node_ids = cs.chunk.node_ids;
      std::sort(ev.node_ids.begin(), ev.node_ids.end());
      ev.desc.chunk_id = cs.chunk.id;
      ev.desc.centroid = centroid * (1.0f / mass);
      ev.desc.half_extents = cs.chunk.half_extents;
      ev.desc.mass_kg = mass;
      ev.desc.initial_velocity = velocity;
      r.events.push_back(ev);
    }
  }

  std::vector<NodeState> nodes_;
  std::vector<LinkState> links_;
  std::vector<ChunkState> chunks_;
  std::unordered_map<std::uint32_t, std::size_t> index_;
};

}  // namespace wf::physics
