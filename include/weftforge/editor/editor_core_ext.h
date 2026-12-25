#pragma once
// Shuttleforge editor core data-layer extension (2026-12-25,
// clean-room, native editor -- no web runtime). Complements
// the existing EditorDocument/CommandStack/EditorApp (untouched):
// those already own the document model, basic commands and
// single/multi selection. This layer adds what they lack as a
// standalone, GUI-free data model: hierarchy with world-matrix
// propagation, box selection, a mergeable command stack with
// capacity + save-point dirty tracking, property reflection
// descriptors with validated batch editing, prefabs with
// instance overrides (apply/revert/diff), and scene
// serialization through the save-versioning envelope.
// NOT wired into EditorApp GUI rendering; no viewport, gizmo
// drawing or platform window is claimed here.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "weftforge/world/save_versioning.h"

namespace wf::editor_ext {

enum class EdError {
  None, NodeNotFound, DuplicateId, CycleRejected, EmptyName,
  InvalidTransform, FieldNotFound, TypeMismatch, OutOfRange,
  ReadOnlyField, PrefabNotFound, OverrideTargetMissing,
  BadSceneDocument, NothingToUndo, NothingToRedo
};
inline const char* ed_error_name(EdError e) {
  switch (e) {
    case EdError::None: return "None";
    case EdError::NodeNotFound: return "NodeNotFound";
    case EdError::DuplicateId: return "DuplicateId";
    case EdError::CycleRejected: return "CycleRejected";
    case EdError::EmptyName: return "EmptyName";
    case EdError::InvalidTransform: return "InvalidTransform";
    case EdError::FieldNotFound: return "FieldNotFound";
    case EdError::TypeMismatch: return "TypeMismatch";
    case EdError::OutOfRange: return "OutOfRange";
    case EdError::ReadOnlyField: return "ReadOnlyField";
    case EdError::PrefabNotFound: return "PrefabNotFound";
    case EdError::OverrideTargetMissing: return "OverrideTargetMissing";
    case EdError::BadSceneDocument: return "BadSceneDocument";
    case EdError::NothingToUndo: return "NothingToUndo";
    case EdError::NothingToRedo: return "NothingToRedo";
  }
  return "?";
}

using NodeId = std::uint64_t;
inline constexpr NodeId kNoNode = 0;
struct Vec3 { double x = 0, y = 0, z = 0; };
// Row-major 4x4, column-vector convention: world = parent * local.
struct Mat4 { std::array<double, 16> m{}; };
inline Mat4 mat_identity() {
  Mat4 r; r.m = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}; return r;
}
inline Mat4 mat_mul(const Mat4& a, const Mat4& b) {
  Mat4 r{};
  for (int i = 0; i < 4; ++i)
    for (int j = 0; j < 4; ++j) {
      double s = 0;
      for (int k = 0; k < 4; ++k) s += a.m[i*4+k] * b.m[k*4+j];
      r.m[i*4+j] = s;
    }
  return r;
}
inline Vec3 mat_apply(const Mat4& a, Vec3 p) {
  return {a.m[0]*p.x + a.m[1]*p.y + a.m[2]*p.z + a.m[3],
          a.m[4]*p.x + a.m[5]*p.y + a.m[6]*p.z + a.m[7],
          a.m[8]*p.x + a.m[9]*p.y + a.m[10]*p.z + a.m[11]};
}

struct Transform {
  Vec3 pos{};
  Vec3 euler_deg{};          // XYZ intrinsic, degrees
  Vec3 scale{1, 1, 1};
  bool valid() const {
    auto fin = [](double v) { return std::isfinite(v); };
    return fin(pos.x) && fin(pos.y) && fin(pos.z) &&
           fin(euler_deg.x) && fin(euler_deg.y) && fin(euler_deg.z) &&
           fin(scale.x) && fin(scale.y) && fin(scale.z) &&
           scale.x != 0 && scale.y != 0 && scale.z != 0;
  }
  Mat4 local_matrix() const {
    const double d = 3.14159265358979323846 / 180.0;
    const double cx = std::cos(euler_deg.x*d), sx = std::sin(euler_deg.x*d);
    const double cy = std::cos(euler_deg.y*d), sy = std::sin(euler_deg.y*d);
    const double cz = std::cos(euler_deg.z*d), sz = std::sin(euler_deg.z*d);
    Mat4 rx = mat_identity(), ry = mat_identity(), rz = mat_identity();
    rx.m[5]=cx; rx.m[6]=-sx; rx.m[9]=sx; rx.m[10]=cx;
    ry.m[0]=cy; ry.m[2]=sy; ry.m[8]=-sy; ry.m[10]=cy;
    rz.m[0]=cz; rz.m[1]=-sz; rz.m[4]=sz; rz.m[5]=cz;
    Mat4 s = mat_identity();
    s.m[0]=scale.x; s.m[5]=scale.y; s.m[10]=scale.z;
    Mat4 t = mat_identity();
    t.m[3]=pos.x; t.m[7]=pos.y; t.m[11]=pos.z;
    return mat_mul(t, mat_mul(rz, mat_mul(ry, mat_mul(rx, s))));
  }
};

// ---- Property reflection ----------------------------------------------
enum class FieldType { Float, Int, Bool, String };
using FieldValue = std::variant<double, std::int64_t, bool, std::string>;
struct FieldDesc {
  std::string name;
  FieldType type = FieldType::Float;
  double min_value = -1e30, max_value = 1e30;  // numeric fields
  bool read_only = false;
};
struct PropertyBag {
  std::vector<FieldDesc> descs;
  std::map<std::string, FieldValue> values;
  const FieldDesc* desc(const std::string& n) const {
    for (const auto& d : descs) if (d.name == n) return &d;
    return nullptr;
  }
  EdError validate(const std::string& n, const FieldValue& v) const {
    const FieldDesc* d = desc(n);
    if (!d) return EdError::FieldNotFound;
    if (d->read_only) return EdError::ReadOnlyField;
    switch (d->type) {
      case FieldType::Float: {
        const double* p = std::get_if<double>(&v);
        if (!p) return EdError::TypeMismatch;
        if (!std::isfinite(*p) || *p < d->min_value || *p > d->max_value)
          return EdError::OutOfRange;
        return EdError::None;
      }
      case FieldType::Int: {
        const std::int64_t* p = std::get_if<std::int64_t>(&v);
        if (!p) return EdError::TypeMismatch;
        if (*p < d->min_value || *p > d->max_value) return EdError::OutOfRange;
        return EdError::None;
      }
      case FieldType::Bool:
        return std::holds_alternative<bool>(v) ? EdError::None
                                                : EdError::TypeMismatch;
      case FieldType::String:
        return std::holds_alternative<std::string>(v) ? EdError::None
                                                       : EdError::TypeMismatch;
    }
    return EdError::TypeMismatch;
  }
  EdError set(const std::string& n, const FieldValue& v) {
    EdError e = validate(n, v);
    if (e != EdError::None) return e;
    values[n] = v;
    return EdError::None;
  }
};
// Fields present (by name+type) in every bag: what a multi-select
// inspector may edit at once.
inline std::vector<FieldDesc> common_fields(
    const std::vector<const PropertyBag*>& bags) {
  std::vector<FieldDesc> out;
  if (bags.empty()) return out;
  for (const auto& d : bags[0]->descs) {
    bool all = true;
    for (std::size_t i = 1; i < bags.size(); ++i) {
      const FieldDesc* o = bags[i]->desc(d.name);
      if (!o || o->type != d.type) { all = false; break; }
    }
    if (all) out.push_back(d);
  }
  return out;
}
// Transactional: validate against every bag first; on any error
// nothing is written.
inline EdError batch_set(std::vector<PropertyBag*> bags,
                         const std::string& name, const FieldValue& v) {
  for (auto* b : bags) {
    EdError e = b->validate(name, v);
    if (e != EdError::None) return e;
  }
  for (auto* b : bags) b->values[name] = v;
  return EdError::None;
}

// ---- Hierarchy ----------------------------------------------------------
struct Node {
  NodeId id = kNoNode;
  std::string name;
  NodeId parent = kNoNode;
  Transform transform;
  PropertyBag props;
  std::string prefab_source;   // prefab name if instance root/member
  std::string prefab_node;     // template node name within prefab
};

class Hierarchy {
 public:
  EdError add(Node node) {
    if (node.name.empty()) return EdError::EmptyName;
    if (!node.transform.valid()) return EdError::InvalidTransform;
    if (node.id == kNoNode) node.id = next_id_++;
    else if (nodes_.count(node.id)) return EdError::DuplicateId;
    else next_id_ = std::max(next_id_, node.id + 1);
    if (node.parent != kNoNode && !nodes_.count(node.parent))
      return EdError::NodeNotFound;
    nodes_[node.id] = std::move(node);
    return EdError::None;
  }
  NodeId create(const std::string& name, NodeId parent, Transform t,
                EdError* err = nullptr) {
    Node n; n.name = name; n.parent = parent; n.transform = t;
    EdError e = add(n);
    if (err) *err = e;
    return e == EdError::None ? next_id_ - 1 : kNoNode;
  }
  bool contains(NodeId id) const { return nodes_.count(id) != 0; }
  Node* get(NodeId id) {
    auto it = nodes_.find(id);
    return it == nodes_.end() ? nullptr : &it->second;
  }
  const Node* get(NodeId id) const {
    auto it = nodes_.find(id);
    return it == nodes_.end() ? nullptr : &it->second;
  }
  std::size_t size() const { return nodes_.size(); }
  std::vector<NodeId> children(NodeId parent) const {
    std::vector<NodeId> out;
    for (const auto& [id, n] : nodes_)
      if (n.parent == parent) out.push_back(id);
    return out;  // map order: ascending id, deterministic
  }
  std::vector<NodeId> roots() const { return children(kNoNode); }
  bool is_ancestor(NodeId anc, NodeId node) const {
    NodeId cur = node;
    while (cur != kNoNode) {
      const Node* n = get(cur);
      if (!n) return false;
      if (n->parent == anc) return true;
      cur = n->parent;
    }
    return false;
  }
  EdError reparent(NodeId id, NodeId new_parent) {
    Node* n = get(id);
    if (!n) return EdError::NodeNotFound;
    if (new_parent != kNoNode && !contains(new_parent))
      return EdError::NodeNotFound;
    if (new_parent == id || is_ancestor(id, new_parent))
      return EdError::CycleRejected;
    n->parent = new_parent;
    return EdError::None;
  }
  EdError rename(NodeId id, const std::string& name) {
    Node* n = get(id);
    if (!n) return EdError::NodeNotFound;
    if (name.empty()) return EdError::EmptyName;
    n->name = name;
    return EdError::None;
  }
  // Subtree ids, parent before children (BFS by ascending id).
  std::vector<NodeId> subtree(NodeId root) const {
    std::vector<NodeId> out, queue{root};
    while (!queue.empty()) {
      NodeId cur = queue.front();
      queue.erase(queue.begin());
      if (!contains(cur)) continue;
      out.push_back(cur);
      for (NodeId c : children(cur)) queue.push_back(c);
    }
    return out;
  }
  // Duplicate subtree with fresh ids; returns new root id.
  NodeId duplicate(NodeId root, EdError* err = nullptr) {
    if (!contains(root)) {
      if (err) *err = EdError::NodeNotFound;
      return kNoNode;
    }
    std::map<NodeId, NodeId> remap;
    NodeId new_root = kNoNode;
    for (NodeId id : subtree(root)) {
      Node copy = *get(id);
      copy.id = kNoNode;
      copy.parent = (id == root) ? get(root)->parent : remap[get(id)->parent];
      if (id == root) copy.name += " copy";
      copy.prefab_source.clear(); copy.prefab_node.clear();
      EdError e = add(copy);
      if (e != EdError::None) { if (err) *err = e; return kNoNode; }
      remap[id] = next_id_ - 1;
      if (id == root) new_root = remap[id];
    }
    if (err) *err = EdError::None;
    return new_root;
  }
  // Removes subtree; returns removed ids (for selection pruning).
  std::vector<NodeId> remove_subtree(NodeId root) {
    std::vector<NodeId> ids = subtree(root);
    for (NodeId id : ids) nodes_.erase(id);
    return ids;
  }
  std::optional<Mat4> world_matrix(NodeId id) const {
    const Node* n = get(id);
    if (!n) return std::nullopt;
    Mat4 local = n->transform.local_matrix();
    if (n->parent == kNoNode) return local;
    auto p = world_matrix(n->parent);
    if (!p) return std::nullopt;
    return mat_mul(*p, local);
  }
  std::optional<Vec3> world_position(NodeId id) const {
    auto m = world_matrix(id);
    if (!m) return std::nullopt;
    return Vec3{m->m[3], m->m[7], m->m[11]};
  }
  const std::map<NodeId, Node>& nodes() const { return nodes_; }
  NodeId next_id() const { return next_id_; }
  void restore_next_id(NodeId v) { next_id_ = v; }

 private:
  std::map<NodeId, Node> nodes_;
  NodeId next_id_ = 1;
};

// ---- Selection ----------------------------------------------------------
struct Selection {
  std::set<NodeId> ids;
  NodeId primary = kNoNode;
  void select_single(NodeId id) { ids = {id}; primary = id; }
  void add(NodeId id) { ids.insert(id); primary = id; }
  void toggle(NodeId id) {
    if (ids.erase(id)) {
      if (primary == id) primary = ids.empty() ? kNoNode : *ids.rbegin();
    } else add(id);
  }
  void clear() { ids.clear(); primary = kNoNode; }
  void prune(const Hierarchy& h) {
    for (auto it = ids.begin(); it != ids.end();)
      it = h.contains(*it) ? std::next(it) : ids.erase(it);
    if (!h.contains(primary))
      primary = ids.empty() ? kNoNode : *ids.rbegin();
  }
  // Box select over projected screen points (caller projects;
  // this layer owns no camera). Inclusive rectangle, either
  // drag direction. Additive keeps the existing selection.
  void box_select(const std::map<NodeId, std::pair<double, double>>& pts,
                  double x0, double y0, double x1, double y1,
                  bool additive) {
    const double lo_x = std::min(x0, x1), hi_x = std::max(x0, x1);
    const double lo_y = std::min(y0, y1), hi_y = std::max(y0, y1);
    if (!additive) clear();
    for (const auto& [id, p] : pts)
      if (p.first >= lo_x && p.first <= hi_x && p.second >= lo_y &&
          p.second <= hi_y)
        add(id);
  }
};

// ---- Mergeable command stack --------------------------------------------
struct EditCommand {
  std::string label;
  std::string merge_key;  // non-empty: consecutive same-key edits merge
  std::function<void()> apply;
  std::function<void()> revert;
};
class CommandStack {
 public:
  explicit CommandStack(std::size_t capacity = 128)
      : capacity_(capacity == 0 ? 1 : capacity) {}
  void execute(EditCommand cmd) {
    // A fresh edit truncates the redo tail; if the save point
    // lived in that tail it becomes unreachable -> always dirty
    // until the next mark_saved().
    if (index_ < stack_.size()) {
      if (save_index_ > static_cast<long>(index_)) save_valid_ = false;
      stack_.erase(stack_.begin() + static_cast<long>(index_),
                   stack_.end());
    }
    cmd.apply();
    if (!cmd.merge_key.empty() && index_ > 0 &&
        stack_[index_ - 1].merge_key == cmd.merge_key) {
      // Drag merge: keep the original revert (pre-drag state),
      // adopt the newest apply. One undo returns to drag start.
      stack_[index_ - 1].apply = std::move(cmd.apply);
      stack_[index_ - 1].label = std::move(cmd.label);
      return;
    }
    stack_.push_back(std::move(cmd));
    ++index_;
    while (stack_.size() > capacity_) {
      stack_.erase(stack_.begin());
      --index_;
      if (save_valid_) {
        if (save_index_ == 0) save_valid_ = false;  // saved state evicted
        else --save_index_;
      }
    }
  }
  EdError undo() {
    if (index_ == 0) return EdError::NothingToUndo;
    stack_[--index_].revert();
    return EdError::None;
  }
  EdError redo() {
    if (index_ >= stack_.size()) return EdError::NothingToRedo;
    stack_[index_++].apply();
    return EdError::None;
  }
  void mark_saved() {
    save_index_ = static_cast<long>(index_);
    save_valid_ = true;
  }
  bool dirty() const {
    return !save_valid_ || save_index_ != static_cast<long>(index_);
  }
  std::size_t depth() const { return index_; }
  std::size_t size() const { return stack_.size(); }

 private:
  std::vector<EditCommand> stack_;
  std::size_t index_ = 0;   // commands currently applied
  std::size_t capacity_;
  long save_index_ = 0;
  bool save_valid_ = true;
};

// ---- Prefabs --------------------------------------------------------------
struct PrefabNode {
  std::string name;
  int parent_index = -1;  // index into PrefabDef::nodes, -1 = root
  Transform transform;
  PropertyBag props;
};
struct PrefabDef {
  std::string name;
  std::vector<PrefabNode> nodes;  // nodes[0] is the root
};
struct PrefabInstance {
  std::string prefab_name;
  NodeId root = kNoNode;
  std::map<std::string, NodeId> by_template_name;
  // "templateNode.field" -> overridden value
  std::map<std::string, FieldValue> overrides;
};

class PrefabLibrary {
 public:
  EdError define(PrefabDef def) {
    if (def.name.empty() || def.nodes.empty()) return EdError::EmptyName;
    if (defs_.count(def.name)) return EdError::DuplicateId;
    std::set<std::string> seen;
    for (std::size_t i = 0; i < def.nodes.size(); ++i) {
      const auto& n = def.nodes[i];
      if (n.name.empty() || !seen.insert(n.name).second)
        return EdError::DuplicateId;
      if (n.parent_index < -1 ||
          n.parent_index >= static_cast<int>(i))
        return EdError::CycleRejected;  // parents must precede children
      if (!n.transform.valid()) return EdError::InvalidTransform;
    }
    defs_[def.name] = std::move(def);
    return EdError::None;
  }
  const PrefabDef* get(const std::string& name) const {
    auto it = defs_.find(name);
    return it == defs_.end() ? nullptr : &it->second;
  }
  // Instantiate under `parent`, applying "node.field" overrides.
  // Transactional: any bad override leaves the hierarchy untouched.
  EdError instantiate(const std::string& name, Hierarchy& h, NodeId parent,
                      const std::map<std::string, FieldValue>& overrides,
                      PrefabInstance& out) const {
    const PrefabDef* def = get(name);
    if (!def) return EdError::PrefabNotFound;
    // Validate overrides against template bags first.
    for (const auto& [key, value] : overrides) {
      const auto dot = key.rfind('.');
      if (dot == std::string::npos) return EdError::OverrideTargetMissing;
      const std::string node_name = key.substr(0, dot);
      const std::string field = key.substr(dot + 1);
      const PrefabNode* pn = nullptr;
      for (const auto& n : def->nodes)
        if (n.name == node_name) pn = &n;
      if (!pn) return EdError::OverrideTargetMissing;
      PropertyBag probe = pn->props;
      EdError e = probe.validate(field, value);
      if (e != EdError::None) return e;
    }
    std::vector<NodeId> created;
    for (std::size_t i = 0; i < def->nodes.size(); ++i) {
      const PrefabNode& pn = def->nodes[i];
      Node node;
      node.name = pn.name;
      node.parent = pn.parent_index < 0
                        ? parent
                        : created[static_cast<std::size_t>(pn.parent_index)];
      node.transform = pn.transform;
      node.props = pn.props;
      node.prefab_source = name;
      node.prefab_node = pn.name;
      EdError e = h.add(node);
      if (e != EdError::None) {
        for (NodeId id : created) h.remove_subtree(id);
        return e;
      }
      created.push_back(h.next_id() - 1);
    }
    out.prefab_name = name;
    out.root = created[0];
    out.overrides = overrides;
    for (std::size_t i = 0; i < def->nodes.size(); ++i)
      out.by_template_name[def->nodes[i].name] = created[i];
    for (const auto& [key, value] : overrides) {
      const auto dot = key.rfind('.');
      Node* n = h.get(out.by_template_name[key.substr(0, dot)]);
      n->props.values[key.substr(dot + 1)] = value;
    }
    return EdError::None;
  }
  // Diff: fields where the live instance differs from the
  // template (whether set via overrides or edited afterwards).
  std::map<std::string, FieldValue> diff(const PrefabInstance& inst,
                                         const Hierarchy& h) const {
    std::map<std::string, FieldValue> out;
    const PrefabDef* def = get(inst.prefab_name);
    if (!def) return out;
    for (const auto& pn : def->nodes) {
      auto it = inst.by_template_name.find(pn.name);
      if (it == inst.by_template_name.end()) continue;
      const Node* live = h.get(it->second);
      if (!live) continue;
      for (const auto& [field, value] : live->props.values) {
        auto tit = pn.props.values.find(field);
        if (tit == pn.props.values.end() || !(tit->second == value))
          out[pn.name + "." + field] = value;
      }
    }
    return out;
  }
  // Apply instance diffs back into the template definition.
  EdError apply_overrides(PrefabInstance& inst, const Hierarchy& h) {
    auto it = defs_.find(inst.prefab_name);
    if (it == defs_.end()) return EdError::PrefabNotFound;
    for (const auto& [key, value] : diff(inst, h)) {
      const auto dot = key.rfind('.');
      for (auto& pn : it->second.nodes)
        if (pn.name == key.substr(0, dot))
          pn.props.values[key.substr(dot + 1)] = value;
    }
    inst.overrides.clear();
    return EdError::None;
  }
  // Revert instance fields to template values, drop overrides.
  EdError revert_overrides(PrefabInstance& inst, Hierarchy& h) const {
    const PrefabDef* def = get(inst.prefab_name);
    if (!def) return EdError::PrefabNotFound;
    for (const auto& pn : def->nodes) {
      auto it = inst.by_template_name.find(pn.name);
      if (it == inst.by_template_name.end()) continue;
      if (Node* live = h.get(it->second)) live->props.values = pn.props.values;
    }
    inst.overrides.clear();
    return EdError::None;
  }

 private:
  std::map<std::string, PrefabDef> defs_;
};

// ---- Scene serialization via the save envelope ---------------------------
inline world::SaveValue field_to_save(const FieldValue& v) {
  return std::visit(
      [](const auto& x) -> world::SaveValue {
        using T = std::decay_t<decltype(x)>;
        if constexpr (std::is_same_v<T, double>) return world::SaveValue(x);
        else if constexpr (std::is_same_v<T, std::int64_t>)
          return world::SaveValue(x);
        else if constexpr (std::is_same_v<T, bool>) return world::SaveValue(x);
        else return world::SaveValue(x);
      },
      v);
}
inline world::SaveValue scene_to_save(const Hierarchy& h,
                                      const std::string& scene_name) {
  world::SaveArray arr;
  for (const auto& [id, n] : h.nodes()) {
    world::SaveObject o;
    o["id"] = world::SaveValue(static_cast<std::int64_t>(id));
    o["name"] = world::SaveValue(n.name);
    o["parent"] = world::SaveValue(static_cast<std::int64_t>(n.parent));
    auto vec = [](Vec3 v) {
      return world::SaveValue(world::SaveArray{
          world::SaveValue(v.x), world::SaveValue(v.y),
          world::SaveValue(v.z)});
    };
    o["pos"] = vec(n.transform.pos);
    o["euler"] = vec(n.transform.euler_deg);
    o["scale"] = vec(n.transform.scale);
    o["prefab"] = world::SaveValue(n.prefab_source);
    o["prefab_node"] = world::SaveValue(n.prefab_node);
    world::SaveArray descs;
    for (const auto& d : n.props.descs) {
      world::SaveObject dd;
      dd["name"] = world::SaveValue(d.name);
      dd["type"] = world::SaveValue(static_cast<std::int64_t>(d.type));
      dd["min"] = world::SaveValue(d.min_value);
      dd["max"] = world::SaveValue(d.max_value);
      dd["ro"] = world::SaveValue(d.read_only);
      descs.push_back(world::SaveValue(std::move(dd)));
    }
    o["descs"] = world::SaveValue(std::move(descs));
    world::SaveObject vals;
    for (const auto& [k, v] : n.props.values) vals[k] = field_to_save(v);
    o["values"] = world::SaveValue(std::move(vals));
    arr.push_back(world::SaveValue(std::move(o)));
  }
  world::SaveObject root;
  root["kind"] = world::SaveValue("shuttleforge-editor-scene");
  root["name"] = world::SaveValue(scene_name);
  root["next_id"] = world::SaveValue(static_cast<std::int64_t>(h.next_id()));
  root["nodes"] = world::SaveValue(std::move(arr));
  return world::SaveValue(std::move(root));
}
inline std::uint64_t fnv1a64(const std::string& s) {
  std::uint64_t h = 1469598103934665603ull;
  for (unsigned char c : s) { h ^= c; h *= 1099511628211ull; }
  return h;
}
// Packed envelope bytes + content hash of those bytes.
inline std::string pack_scene(const Hierarchy& h, const std::string& name) {
  return world::pack_save(world::kSaveDocCurrentVersion,
                          scene_to_save(h, name));
}
inline EdError unpack_scene(const std::string& bytes, Hierarchy& out,
                            std::string* scene_name = nullptr) {
  world::UnpackedSave u = world::unpack_save(bytes);
  if (!u.ok() || !u.doc.is_object()) return EdError::BadSceneDocument;
  const world::SaveValue* kind = u.doc.find("kind");
  const world::SaveValue* nodes = u.doc.find("nodes");
  if (!kind || !nodes ||
      !std::holds_alternative<std::string>(kind->v) ||
      std::get<std::string>(kind->v) != "shuttleforge-editor-scene" ||
      !std::holds_alternative<world::SaveArray>(nodes->v))
    return EdError::BadSceneDocument;
  Hierarchy tmp;
  auto get_i = [](const world::SaveValue& o, const char* k,
                  std::int64_t& v) {
    const world::SaveValue* f = o.find(k);
    if (!f || !std::holds_alternative<std::int64_t>(f->v)) return false;
    v = std::get<std::int64_t>(f->v);
    return true;
  };
  auto get_s = [](const world::SaveValue& o, const char* k,
                  std::string& v) {
    const world::SaveValue* f = o.find(k);
    if (!f || !std::holds_alternative<std::string>(f->v)) return false;
    v = std::get<std::string>(f->v);
    return true;
  };
  auto get_vec = [](const world::SaveValue& o, const char* k, Vec3& v) {
    const world::SaveValue* f = o.find(k);
    if (!f || !std::holds_alternative<world::SaveArray>(f->v)) return false;
    const auto& a = std::get<world::SaveArray>(f->v);
    if (a.size() != 3) return false;
    double c[3];
    for (int i = 0; i < 3; ++i) {
      if (!std::holds_alternative<double>(a[i].v)) return false;
      c[i] = std::get<double>(a[i].v);
    }
    v = {c[0], c[1], c[2]};
    return true;
  };
  // Parents may appear after children in id order only if ids
  // were assigned that way; insert in two passes by retrying.
  std::vector<const world::SaveValue*> pending;
  for (const auto& nv : std::get<world::SaveArray>(nodes->v))
    pending.push_back(&nv);
  while (!pending.empty()) {
    bool progress = false;
    std::vector<const world::SaveValue*> rest;
    for (const world::SaveValue* nvp : pending) {
      const world::SaveValue& nv = *nvp;
      std::int64_t parent = 0;
      if (!get_i(nv, "parent", parent)) return EdError::BadSceneDocument;
      if (parent != 0 && !tmp.contains(static_cast<NodeId>(parent))) {
        rest.push_back(nvp);
        continue;
      }
      Node node;
      std::int64_t id = 0;
      if (!get_i(nv, "id", id) || !get_s(nv, "name", node.name) ||
          !get_vec(nv, "pos", node.transform.pos) ||
          !get_vec(nv, "euler", node.transform.euler_deg) ||
          !get_vec(nv, "scale", node.transform.scale))
        return EdError::BadSceneDocument;
      node.id = static_cast<NodeId>(id);
      node.parent = static_cast<NodeId>(parent);
      get_s(nv, "prefab", node.prefab_source);
      get_s(nv, "prefab_node", node.prefab_node);
      if (const world::SaveValue* descs = nv.find("descs");
          descs && std::holds_alternative<world::SaveArray>(descs->v)) {
        for (const auto& dv : std::get<world::SaveArray>(descs->v)) {
          FieldDesc d;
          std::int64_t type = 0;
          if (!get_s(dv, "name", d.name) || !get_i(dv, "type", type))
            return EdError::BadSceneDocument;
          d.type = static_cast<FieldType>(type);
          if (const auto* mn = dv.find("min");
              mn && std::holds_alternative<double>(mn->v))
            d.min_value = std::get<double>(mn->v);
          if (const auto* mx = dv.find("max");
              mx && std::holds_alternative<double>(mx->v))
            d.max_value = std::get<double>(mx->v);
          if (const auto* ro = dv.find("ro");
              ro && std::holds_alternative<bool>(ro->v))
            d.read_only = std::get<bool>(ro->v);
          node.props.descs.push_back(std::move(d));
        }
      }
      if (const world::SaveValue* vals = nv.find("values");
          vals && vals->is_object()) {
        for (const auto& [k, v] : *vals->as_object()) {
          const FieldDesc* d = node.props.desc(k);
          if (!d) return EdError::BadSceneDocument;
          FieldValue fv;
          bool ok = true;
          switch (d->type) {
            case FieldType::Float:
              ok = std::holds_alternative<double>(v.v);
              if (ok) fv = std::get<double>(v.v);
              break;
            case FieldType::Int:
              ok = std::holds_alternative<std::int64_t>(v.v);
              if (ok) fv = std::get<std::int64_t>(v.v);
              break;
            case FieldType::Bool:
              ok = std::holds_alternative<bool>(v.v);
              if (ok) fv = std::get<bool>(v.v);
              break;
            case FieldType::String:
              ok = std::holds_alternative<std::string>(v.v);
              if (ok) fv = std::get<std::string>(v.v);
              break;
          }
          if (!ok) return EdError::BadSceneDocument;
          node.props.values[k] = fv;
        }
      }
      if (tmp.add(std::move(node)) != EdError::None)
        return EdError::BadSceneDocument;
      progress = true;
    }
    if (!progress) return EdError::BadSceneDocument;  // dangling parent/cycle
    pending = std::move(rest);
  }
  std::int64_t next_id = 0;
  if (get_i(u.doc, "next_id", next_id) && next_id > 0)
    tmp.restore_next_id(static_cast<NodeId>(next_id));
  if (scene_name) get_s(u.doc, "name", *scene_name);
  out = std::move(tmp);
  return EdError::None;
}

}  // namespace wf::editor_ext
