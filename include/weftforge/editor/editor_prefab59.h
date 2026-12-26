#pragma once

// Shuttleforge editor step 9 (fifty-ninth cut,
// 2026-12-26): prefab data layer. A prefab is a named
// node tree whose nodes carry typed properties; a node
// may nest another prefab, whose tree is expanded under
// it. Instances record per-node-path property overrides
// on top of the expanded base: overrides can be set,
// inspected and reverted (one property, one node, or
// all), and an override equal to the base value removes
// itself so "overridden" always means "differs".
// Cyclic nesting (direct or through a chain) is refused
// by name with the cycle path spelled out, both when a
// definition would close a cycle and when expanding.
// This is the step-9 panel data model; it does not
// replace the prefab support in editor_core_ext.h, and
// real-window prefab editing / scene instantiation /
// GPU upload NOT_VERIFIED.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace wf::editor::prefab59 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kSceneInstantiationVerified = false;
inline constexpr bool kRealGpuVerified = false;
inline constexpr std::size_t kMaxPrefabs = 4096;
inline constexpr std::size_t kMaxNodesPerPrefab = 1024;
inline constexpr std::size_t kMaxPropertiesPerNode = 128;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr std::size_t kMaxTextLength = 1024;
inline constexpr std::size_t kMaxNestingDepth = 16;

// ---- property values -------------------------------------

struct PropValue {
  enum class Kind { Number, Bool, Text };
  Kind kind = Kind::Number;
  double number = 0.0;
  bool boolean = false;
  std::string text;
  static PropValue num(double v) {
    PropValue p;
    p.kind = Kind::Number;
    p.number = v;
    return p;
  }
  static PropValue flag(bool v) {
    PropValue p;
    p.kind = Kind::Bool;
    p.boolean = v;
    return p;
  }
  static PropValue str(std::string v) {
    PropValue p;
    p.kind = Kind::Text;
    p.text = std::move(v);
    return p;
  }
  bool operator==(const PropValue& o) const {
    if (kind != o.kind) return false;
    switch (kind) {
      case Kind::Number: return number == o.number;
      case Kind::Bool: return boolean == o.boolean;
      case Kind::Text: return text == o.text;
    }
    return false;
  }
  bool operator!=(const PropValue& o) const {
    return !(*this == o);
  }
};

inline const char* prop_kind_name(PropValue::Kind kind) {
  switch (kind) {
    case PropValue::Kind::Number: return "number";
    case PropValue::Kind::Bool: return "bool";
    case PropValue::Kind::Text: return "text";
  }
  return "?";
}

// ---- definitions -----------------------------------------

struct PrefabNode {
  std::string name;    // unique within the prefab
  std::string parent;  // node name, empty for the root
  // Non-empty: this node nests that prefab; the nested
  // root's properties form the base and this node's own
  // properties override them in the expansion.
  std::string nested_prefab;
  std::map<std::string, PropValue> properties;
};

struct PrefabDef {
  std::string id;
  std::vector<PrefabNode> nodes;  // exactly one root
  const PrefabNode* find_node(const std::string& name) const {
    for (const PrefabNode& n : nodes)
      if (n.name == name) return &n;
    return nullptr;
  }
  const PrefabNode* root() const {
    for (const PrefabNode& n : nodes)
      if (n.parent.empty()) return &n;
    return nullptr;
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
  return id.find("..") == std::string::npos &&
         id.find('/') == std::string::npos;
}
inline std::string join_path(
    const std::vector<std::string>& parts,
    const std::string& tail) {
  std::string out;
  for (const std::string& part : parts) {
    if (!out.empty()) out += "->";
    out += part;
  }
  if (!tail.empty()) {
    if (!out.empty()) out += "->";
    out += tail;
  }
  return out;
}
}  // namespace detail

// Field/tree validation of one definition in isolation
// (nested targets are a library-level concern).
inline std::string validate_prefab(const PrefabDef& def) {
  if (!detail::valid_id(def.id))
    return "PrefabIdInvalid:id=" + def.id;
  if (def.nodes.empty() ||
      def.nodes.size() > kMaxNodesPerPrefab)
    return "PrefabNodeCountInvalid:id=" + def.id +
           ":count=" + std::to_string(def.nodes.size());
  std::size_t roots = 0;
  for (std::size_t i = 0; i < def.nodes.size(); ++i) {
    const PrefabNode& n = def.nodes[i];
    if (!detail::valid_id(n.name))
      return "PrefabNodeNameInvalid:id=" + def.id +
             ":node=" + n.name;
    if (n.parent.empty()) ++roots;
    if (n.parent == n.name)
      return "PrefabNodeParentSelf:id=" + def.id +
             ":node=" + n.name;
    if (!n.nested_prefab.empty() &&
        !detail::valid_id(n.nested_prefab))
      return "PrefabNestedIdInvalid:id=" + def.id +
             ":node=" + n.name +
             ":nested=" + n.nested_prefab;
    if (n.nested_prefab == def.id)
      return "PrefabNestedCycle:cycle=" + def.id + "->" +
             def.id;
    if (n.properties.size() > kMaxPropertiesPerNode)
      return "PrefabPropertyCountInvalid:id=" + def.id +
             ":node=" + n.name;
    for (const auto& [key, value] : n.properties) {
      if (!detail::valid_id(key))
        return "PrefabPropertyNameInvalid:id=" + def.id +
               ":node=" + n.name + ":property=" + key;
      if (value.kind == PropValue::Kind::Number &&
          !std::isfinite(value.number))
        return "PrefabPropertyNotFinite:id=" + def.id +
               ":node=" + n.name + ":property=" + key;
      if (value.kind == PropValue::Kind::Text &&
          value.text.size() > kMaxTextLength)
        return "PrefabPropertyTextTooLong:id=" + def.id +
               ":node=" + n.name + ":property=" + key;
    }
    for (std::size_t j = i + 1; j < def.nodes.size(); ++j)
      if (def.nodes[j].name == n.name)
        return "PrefabNodeNameDuplicate:id=" + def.id +
               ":node=" + n.name;
  }
  if (roots != 1)
    return "PrefabRootCountInvalid:id=" + def.id +
           ":roots=" + std::to_string(roots);
  for (const PrefabNode& n : def.nodes) {
    if (!n.parent.empty() &&
        def.find_node(n.parent) == nullptr)
      return "PrefabNodeParentDangling:id=" + def.id +
             ":node=" + n.name + ":parent=" + n.parent;
    // Parent cycle: bounded walk to the root.
    std::vector<std::string> chain;
    std::string cur = n.name;
    while (!cur.empty()) {
      if (std::find(chain.begin(), chain.end(), cur) !=
          chain.end())
        return "PrefabNodeParentCycle:id=" + def.id +
               ":cycle=" + detail::join_path(chain, cur);
      chain.push_back(cur);
      cur = def.find_node(cur)->parent;
    }
  }
  return "";
}

// ---- expansion -------------------------------------------

struct ExpandedNode {
  std::string path;  // "root/child/..." in the instance
  std::string name;
  std::string source_prefab;
  std::string source_node;
  std::size_t depth = 0;  // nesting depth of the source
  std::map<std::string, PropValue> properties;
};

struct ExpandResult {
  std::string error;
  std::vector<ExpandedNode> nodes;
  bool ok() const { return error.empty(); }
  const ExpandedNode* find(const std::string& path) const {
    for (const ExpandedNode& n : nodes)
      if (n.path == path) return &n;
    return nullptr;
  }
};

// ---- instances -------------------------------------------

struct PrefabInstance {
  std::string instance_id;
  std::string prefab_id;
  // node path -> property -> override value
  std::map<std::string, std::map<std::string, PropValue>>
      overrides;
  std::size_t override_count() const {
    std::size_t total = 0;
    for (const auto& [path, props] : overrides)
      total += props.size();
    return total;
  }
  bool is_overridden(const std::string& path,
                     const std::string& property) const {
    const auto it = overrides.find(path);
    return it != overrides.end() &&
           it->second.count(property) != 0;
  }
};

// ---- library ---------------------------------------------

class PrefabLibrary {
 public:
  // Validate and register. A nested reference may point
  // at a prefab not defined yet (forward reference), but
  // a definition that would close a nesting cycle
  // through already-registered prefabs is refused by
  // name and the library is left untouched.
  std::string add(PrefabDef def) {
    const std::string err = validate_prefab(def);
    if (!err.empty()) return err;
    if (find(def.id) != nullptr)
      return "PrefabIdDuplicate:id=" + def.id;
    if (defs_.size() >= kMaxPrefabs)
      return "PrefabLibraryFull:count=" +
             std::to_string(defs_.size());
    for (const PrefabNode& n : def.nodes) {
      if (n.nested_prefab.empty()) continue;
      std::vector<std::string> stack = {def.id};
      const std::string cycle =
          cycle_through(n.nested_prefab, def.id, &stack);
      if (!cycle.empty())
        return "PrefabNestedCycle:cycle=" + cycle;
    }
    defs_.push_back(std::move(def));
    ++revision_;
    return "";
  }

  // Refused while another prefab nests this one.
  std::string remove(const std::string& id) {
    if (find(id) == nullptr)
      return "PrefabUnknown:id=" + id;
    for (const PrefabDef& def : defs_)
      for (const PrefabNode& n : def.nodes)
        if (n.nested_prefab == id && def.id != id)
          return "PrefabInUse:id=" + id +
                 ":nested_by=" + def.id;
    defs_.erase(
        std::remove_if(defs_.begin(), defs_.end(),
                       [&id](const PrefabDef& d) {
                         return d.id == id;
                       }),
        defs_.end());
    ++revision_;
    return "";
  }

  const PrefabDef* find(const std::string& id) const {
    for (const PrefabDef& d : defs_)
      if (d.id == id) return &d;
    return nullptr;
  }
  std::size_t size() const { return defs_.size(); }
  std::uint64_t revision() const { return revision_; }

  // Flatten a prefab (nested trees inlined under their
  // host node path). Missing nested targets, nesting
  // cycles and depth overflow are refused by name.
  ExpandResult expand(const std::string& prefab_id) const {
    ExpandResult out;
    const PrefabDef* def = find(prefab_id);
    if (def == nullptr) {
      out.error = "PrefabUnknown:id=" + prefab_id;
      return out;
    }
    std::vector<std::string> stack;
    out.error = expand_into(*def, "", 0, &stack, &out.nodes);
    if (!out.error.empty()) {
      out.nodes.clear();
      return out;
    }
    // A host child and a nested child can land on the same
    // path; overrides address nodes by path, so that
    // collision is refused instead of shadowing one node.
    for (std::size_t i = 0; i < out.nodes.size(); ++i)
      for (std::size_t j = i + 1; j < out.nodes.size(); ++j)
        if (out.nodes[j].path == out.nodes[i].path) {
          out.error = "PrefabExpandedPathDuplicate:id=" +
                      prefab_id +
                      ":path=" + out.nodes[i].path;
          out.nodes.clear();
          return out;
        }
    return out;
  }

  // Create an instance record after checking the prefab
  // expands cleanly, so a broken prefab never yields an
  // instance.
  std::string make_instance(const std::string& instance_id,
                            const std::string& prefab_id,
                            PrefabInstance* out) const {
    if (!detail::valid_id(instance_id))
      return "PrefabInstanceIdInvalid:id=" + instance_id;
    const ExpandResult expanded = expand(prefab_id);
    if (!expanded.ok()) return expanded.error;
    out->instance_id = instance_id;
    out->prefab_id = prefab_id;
    out->overrides.clear();
    return "";
  }

  // Set one override. The node path and property must
  // exist in the current expansion and the value kind
  // must match the base property; setting the base value
  // removes any existing override instead of recording a
  // no-op.
  std::string set_override(PrefabInstance* instance,
                           const std::string& path,
                           const std::string& property,
                           const PropValue& value) const {
    const ExpandResult base = expand(instance->prefab_id);
    if (!base.ok()) return base.error;
    const ExpandedNode* node = base.find(path);
    if (node == nullptr)
      return "PrefabOverrideNodeUnknown:instance=" +
             instance->instance_id + ":path=" + path;
    const auto it = node->properties.find(property);
    if (it == node->properties.end())
      return "PrefabOverridePropertyUnknown:instance=" +
             instance->instance_id + ":path=" + path +
             ":property=" + property;
    if (it->second.kind != value.kind)
      return "PrefabOverrideKindMismatch:instance=" +
             instance->instance_id + ":path=" + path +
             ":property=" + property + ":base=" +
             prop_kind_name(it->second.kind) + ":override=" +
             prop_kind_name(value.kind);
    if (value.kind == PropValue::Kind::Number &&
        !std::isfinite(value.number))
      return "PrefabOverrideNotFinite:instance=" +
             instance->instance_id + ":path=" + path +
             ":property=" + property;
    if (value == it->second) {
      (void)revert_override(instance, path, property);
      return "";
    }
    instance->overrides[path][property] = value;
    return "";
  }

  // Revert one property; false when it was not overridden.
  bool revert_override(PrefabInstance* instance,
                       const std::string& path,
                       const std::string& property) const {
    const auto it = instance->overrides.find(path);
    if (it == instance->overrides.end()) return false;
    const bool erased = it->second.erase(property) != 0;
    if (it->second.empty()) instance->overrides.erase(it);
    return erased;
  }

  // Revert every override on one node path; returns how
  // many properties were reverted.
  std::size_t revert_node(PrefabInstance* instance,
                          const std::string& path) const {
    const auto it = instance->overrides.find(path);
    if (it == instance->overrides.end()) return 0;
    const std::size_t count = it->second.size();
    instance->overrides.erase(it);
    return count;
  }

  std::size_t revert_all(PrefabInstance* instance) const {
    const std::size_t count = instance->override_count();
    instance->overrides.clear();
    return count;
  }

  // Expansion with the instance's overrides applied. An
  // override whose node/property no longer exists in the
  // prefab (definition changed under it) is refused by
  // name rather than silently dropped.
  ExpandResult resolve(const PrefabInstance& instance) const {
    ExpandResult out = expand(instance.prefab_id);
    if (!out.ok()) return out;
    for (const auto& [path, props] : instance.overrides) {
      ExpandedNode* node = nullptr;
      for (ExpandedNode& n : out.nodes)
        if (n.path == path) node = &n;
      if (node == nullptr) {
        out.error = "PrefabOverrideDangling:instance=" +
                    instance.instance_id + ":path=" + path;
        out.nodes.clear();
        return out;
      }
      for (const auto& [property, value] : props) {
        const auto it = node->properties.find(property);
        if (it == node->properties.end() ||
            it->second.kind != value.kind) {
          out.error = "PrefabOverrideDangling:instance=" +
                      instance.instance_id + ":path=" + path +
                      ":property=" + property;
          out.nodes.clear();
          return out;
        }
        it->second = value;
      }
    }
    return out;
  }

 private:
  // If nesting `from` can reach `target` through
  // registered definitions, return the cycle path
  // "target->...->target"; `stack` starts as {target}.
  std::string cycle_through(const std::string& from,
                            const std::string& target,
                            std::vector<std::string>* stack)
      const {
    if (from == target)
      return detail::join_path(*stack, target);
    const PrefabDef* def = find(from);
    if (def == nullptr) return "";  // forward reference
    if (std::find(stack->begin(), stack->end(), from) !=
        stack->end())
      return "";  // already on this walk, no new cycle
    stack->push_back(from);
    for (const PrefabNode& n : def->nodes) {
      if (n.nested_prefab.empty()) continue;
      const std::string cycle =
          cycle_through(n.nested_prefab, target, stack);
      if (!cycle.empty()) return cycle;
    }
    stack->pop_back();
    return "";
  }

  std::string expand_into(const PrefabDef& def,
                          const std::string& prefix,
                          std::size_t depth,
                          std::vector<std::string>* stack,
                          std::vector<ExpandedNode>* out)
      const {
    if (depth > kMaxNestingDepth)
      return "PrefabNestingTooDeep:id=" + def.id +
             ":depth=" + std::to_string(depth);
    if (std::find(stack->begin(), stack->end(), def.id) !=
        stack->end())
      return "PrefabNestedCycle:cycle=" +
             detail::join_path(*stack, def.id);
    stack->push_back(def.id);
    // Emit in tree order: root first, then children
    // breadth-by-parent in definition order. Paths are
    // built from the parent chain.
    std::map<std::string, std::string> path_of;
    std::vector<const PrefabNode*> order;
    order.push_back(def.root());
    for (std::size_t i = 0; i < order.size(); ++i)
      for (const PrefabNode& n : def.nodes)
        if (n.parent == order[i]->name) order.push_back(&n);
    for (const PrefabNode* node : order) {
      std::string path;
      if (node->parent.empty()) {
        path = prefix.empty() ? node->name : prefix;
      } else {
        path = path_of[node->parent] + "/" + node->name;
      }
      path_of[node->name] = path;
      if (node->nested_prefab.empty()) {
        ExpandedNode expanded;
        expanded.path = path;
        expanded.name = node->name;
        expanded.source_prefab = def.id;
        expanded.source_node = node->name;
        expanded.depth = depth;
        expanded.properties = node->properties;
        out->push_back(std::move(expanded));
        continue;
      }
      const PrefabDef* nested = find(node->nested_prefab);
      if (nested == nullptr) {
        stack->pop_back();
        return "PrefabNestedMissing:id=" + def.id +
               ":node=" + node->name +
               ":nested=" + node->nested_prefab;
      }
      const std::size_t before = out->size();
      const std::string err = expand_into(
          *nested, path, depth + 1, stack, out);
      if (!err.empty()) {
        stack->pop_back();
        return err;
      }
      // The nested root lands exactly on the host path;
      // host properties override its base values.
      for (std::size_t i = before; i < out->size(); ++i)
        if ((*out)[i].path == path) {
          for (const auto& [key, value] : node->properties)
            (*out)[i].properties[key] = value;
          break;
        }
    }
    stack->pop_back();
    return "";
  }

  std::vector<PrefabDef> defs_;
  std::uint64_t revision_ = 0;
};

inline std::string describe_library(
    const PrefabLibrary& library) {
  return "PrefabLibrary prefabs=" +
         std::to_string(library.size()) +
         " revision=" + std::to_string(library.revision()) +
         " real_window=NOT_VERIFIED"
         " scene_instantiation=NOT_VERIFIED"
         " real_gpu=NOT_VERIFIED";
}

}  // namespace wf::editor::prefab59
