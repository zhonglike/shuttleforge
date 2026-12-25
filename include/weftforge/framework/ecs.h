#pragma once

// Shuttleforge ECS software layer (2026-12-25, clean-room).
//
// The repository previously had a scene node graph but no ECS.
// This header-only layer adds: generational entity handles,
// explicit component registration, sparse-set component storage,
// with/without/optional queries with stable (entity-index)
// iteration order, a deferred command buffer for safe structural
// changes during iteration, parent/child relations, tick-based
// added/changed/removed change detection, and a system schedule
// builder that detects read/write conflicts and stages systems
// so conflicting systems never share a stage.
//
// Honest scope: single-threaded world mutation (parallelism is
// the caller's job via core/parallel_for.h over query results),
// no archetype chunking, no serialization, not wired into the
// scene graph / renderer / editor. Real game load NOT_VERIFIED.

#include <algorithm>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <string>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace wf::ecs {

enum class EcsError {
  None,
  DuplicateComponentName,
  ComponentAlreadyRegistered,
  UnregisteredComponent,
  UnknownComponentId,
  StaleEntity,        // generation mismatch / destroyed / never existed
  ComponentMissing,
  ComponentAlreadyPresent,
  HierarchyCycle,
  DuplicateSystemName,
  UnknownSystemDependency,
  CyclicSystemDependency,
  InvalidName,
};

struct Entity {
  std::uint32_t index = std::numeric_limits<std::uint32_t>::max();
  std::uint32_t generation = 0;
  bool valid() const {
    return index != std::numeric_limits<std::uint32_t>::max();
  }
  bool operator==(const Entity& o) const {
    return index == o.index && generation == o.generation;
  }
  bool operator!=(const Entity& o) const { return !(*this == o); }
};
inline constexpr Entity kNullEntity{};

using ComponentId = std::uint32_t;
inline constexpr ComponentId kInvalidComponent =
    std::numeric_limits<ComponentId>::max();

struct RemovedRecord {
  Entity entity;
  ComponentId component = kInvalidComponent;
  std::uint64_t tick = 0;
};

namespace detail {

struct StorageBase {
  virtual ~StorageBase() = default;
  virtual bool has(std::uint32_t index) const = 0;
  virtual bool remove(std::uint32_t index) = 0;
  virtual const std::vector<Entity>& dense_entities() const = 0;
  virtual std::uint64_t added_tick(std::uint32_t index) const = 0;
  virtual std::uint64_t changed_tick(std::uint32_t index) const = 0;
  virtual void set_changed_tick(std::uint32_t index, std::uint64_t t) = 0;
  virtual std::size_t size() const = 0;
};

// Sparse set: O(1) has/get/remove, dense iteration. Removal is
// swap-with-last, so dense order is NOT stable; queries sort by
// entity index to give callers a deterministic order.
template <typename T>
class SparseSet : public StorageBase {
 public:
  bool has(std::uint32_t index) const override {
    return index < sparse_.size() && sparse_[index] >= 0;
  }
  T* get(std::uint32_t index) {
    return has(index) ? &values_[static_cast<std::size_t>(sparse_[index])]
                      : nullptr;
  }
  const T* get(std::uint32_t index) const {
    return has(index) ? &values_[static_cast<std::size_t>(sparse_[index])]
                      : nullptr;
  }
  // Caller guarantees absence.
  void insert(Entity e, T value, std::uint64_t tick) {
    if (e.index >= sparse_.size()) sparse_.resize(e.index + 1, -1);
    sparse_[e.index] = static_cast<std::int32_t>(values_.size());
    entities_.push_back(e);
    values_.push_back(std::move(value));
    added_.push_back(tick);
    changed_.push_back(tick);
  }
  bool remove(std::uint32_t index) override {
    if (!has(index)) return false;
    const std::size_t pos = static_cast<std::size_t>(sparse_[index]);
    const std::size_t last = values_.size() - 1;
    if (pos != last) {
      entities_[pos] = entities_[last];
      values_[pos] = std::move(values_[last]);
      added_[pos] = added_[last];
      changed_[pos] = changed_[last];
      sparse_[entities_[pos].index] = static_cast<std::int32_t>(pos);
    }
    entities_.pop_back();
    values_.pop_back();
    added_.pop_back();
    changed_.pop_back();
    sparse_[index] = -1;
    return true;
  }
  const std::vector<Entity>& dense_entities() const override {
    return entities_;
  }
  std::uint64_t added_tick(std::uint32_t index) const override {
    return has(index) ? added_[static_cast<std::size_t>(sparse_[index])] : 0;
  }
  std::uint64_t changed_tick(std::uint32_t index) const override {
    return has(index) ? changed_[static_cast<std::size_t>(sparse_[index])]
                      : 0;
  }
  void set_changed_tick(std::uint32_t index, std::uint64_t t) override {
    if (has(index)) changed_[static_cast<std::size_t>(sparse_[index])] = t;
  }
  std::size_t size() const override { return values_.size(); }

 private:
  std::vector<std::int32_t> sparse_;
  std::vector<Entity> entities_;
  std::vector<T> values_;
  std::vector<std::uint64_t> added_;
  std::vector<std::uint64_t> changed_;
};

}  // namespace detail

struct Parent {
  Entity parent = kNullEntity;
};

struct QuerySpec {
  std::vector<ComponentId> with;      // all required
  std::vector<ComponentId> without;   // none may be present
  std::vector<ComponentId> optional;  // validated, not filtered on
};

struct QueryResult {
  EcsError error = EcsError::None;
  std::vector<Entity> entities;  // sorted by entity index
};

class World {
 public:
  World() { register_component<Parent>("wf.Parent"); }

  // --- component registration ---------------------------------
  template <typename T>
  std::pair<ComponentId, EcsError> register_component(const std::string& name) {
    if (name.empty()) return {kInvalidComponent, EcsError::InvalidName};
    const std::type_index key(typeid(T));
    if (by_type_.count(key)) {
      return {by_type_[key], EcsError::ComponentAlreadyRegistered};
    }
    if (by_name_.count(name)) {
      return {kInvalidComponent, EcsError::DuplicateComponentName};
    }
    const ComponentId id = static_cast<ComponentId>(storages_.size());
    storages_.push_back(std::make_unique<detail::SparseSet<T>>());
    names_.push_back(name);
    by_type_[key] = id;
    by_name_[name] = id;
    return {id, EcsError::None};
  }

  template <typename T>
  ComponentId component_id() const {
    auto it = by_type_.find(std::type_index(typeid(T)));
    return it == by_type_.end() ? kInvalidComponent : it->second;
  }
  ComponentId component_id(const std::string& name) const {
    auto it = by_name_.find(name);
    return it == by_name_.end() ? kInvalidComponent : it->second;
  }
  const std::string* component_name(ComponentId id) const {
    return id < names_.size() ? &names_[id] : nullptr;
  }
  std::size_t component_count() const { return storages_.size(); }

  // --- entities ------------------------------------------------
  Entity create() {
    std::uint32_t index;
    if (!free_.empty()) {
      index = free_.back();
      free_.pop_back();
    } else {
      index = static_cast<std::uint32_t>(generations_.size());
      generations_.push_back(0);
      alive_.push_back(false);
    }
    alive_[index] = true;
    ++alive_count_;
    return Entity{index, generations_[index]};
  }

  bool alive(Entity e) const {
    return e.valid() && e.index < generations_.size() && alive_[e.index] &&
           generations_[e.index] == e.generation;
  }
  std::size_t alive_count() const { return alive_count_; }

  EcsError destroy(Entity e) {
    if (!alive(e)) return EcsError::StaleEntity;
    for (ComponentId id = 0; id < storages_.size(); ++id) {
      if (storages_[id]->remove(e.index)) {
        removed_.push_back(RemovedRecord{e, id, tick_});
      }
    }
    alive_[e.index] = false;
    ++generations_[e.index];  // stale handles now mismatch
    free_.push_back(e.index);
    --alive_count_;
    return EcsError::None;
  }

  // --- components ----------------------------------------------
  template <typename T>
  EcsError emplace(Entity e, T value) {
    if (!alive(e)) return EcsError::StaleEntity;
    auto* set = set_for<T>();
    if (!set) return EcsError::UnregisteredComponent;
    if (set->has(e.index)) return EcsError::ComponentAlreadyPresent;
    set->insert(e, std::move(value), tick_);
    return EcsError::None;
  }

  // Insert or overwrite; overwrite counts as a change.
  template <typename T>
  EcsError upsert(Entity e, T value) {
    if (!alive(e)) return EcsError::StaleEntity;
    auto* set = set_for<T>();
    if (!set) return EcsError::UnregisteredComponent;
    if (T* existing = set->get(e.index)) {
      *existing = std::move(value);
      set->set_changed_tick(e.index, tick_);
      return EcsError::None;
    }
    set->insert(e, std::move(value), tick_);
    return EcsError::None;
  }

  template <typename T>
  T* get(Entity e) {
    if (!alive(e)) return nullptr;
    auto* set = set_for<T>();
    return set ? set->get(e.index) : nullptr;
  }
  template <typename T>
  const T* get(Entity e) const {
    if (!alive(e)) return nullptr;
    const auto* set = set_for<T>();
    return set ? set->get(e.index) : nullptr;
  }
  template <typename T>
  bool has(Entity e) const {
    return get<T>(e) != nullptr;
  }
  bool has(Entity e, ComponentId id) const {
    return alive(e) && id < storages_.size() && storages_[id]->has(e.index);
  }

  template <typename T>
  EcsError remove(Entity e) {
    if (!alive(e)) return EcsError::StaleEntity;
    const ComponentId id = component_id<T>();
    if (id == kInvalidComponent) return EcsError::UnregisteredComponent;
    if (!storages_[id]->remove(e.index)) return EcsError::ComponentMissing;
    removed_.push_back(RemovedRecord{e, id, tick_});
    return EcsError::None;
  }

  // Mutable get() does not auto-mark; callers that mutate through
  // the pointer call mark_changed so change detection stays honest.
  template <typename T>
  EcsError mark_changed(Entity e) {
    if (!alive(e)) return EcsError::StaleEntity;
    const ComponentId id = component_id<T>();
    if (id == kInvalidComponent) return EcsError::UnregisteredComponent;
    if (!storages_[id]->has(e.index)) return EcsError::ComponentMissing;
    storages_[id]->set_changed_tick(e.index, tick_);
    return EcsError::None;
  }

  // --- ticks / change detection --------------------------------
  std::uint64_t tick() const { return tick_; }
  std::uint64_t advance_tick() { return ++tick_; }

  template <typename T>
  std::vector<Entity> added_since(std::uint64_t since) const {
    return tick_filter<T>(since, true);
  }
  template <typename T>
  std::vector<Entity> changed_since(std::uint64_t since) const {
    return tick_filter<T>(since, false);
  }
  const std::vector<RemovedRecord>& removed_log() const { return removed_; }
  void clear_removed_log() { removed_.clear(); }

  // --- query ----------------------------------------------------
  QueryResult query(const QuerySpec& spec) const {
    QueryResult out;
    for (ComponentId id : spec.with)
      if (id >= storages_.size()) { out.error = EcsError::UnknownComponentId; return out; }
    for (ComponentId id : spec.without)
      if (id >= storages_.size()) { out.error = EcsError::UnknownComponentId; return out; }
    for (ComponentId id : spec.optional)
      if (id >= storages_.size()) { out.error = EcsError::UnknownComponentId; return out; }

    std::vector<Entity> candidates;
    if (spec.with.empty()) {
      candidates.reserve(alive_count_);
      for (std::uint32_t i = 0; i < generations_.size(); ++i)
        if (alive_[i]) candidates.push_back(Entity{i, generations_[i]});
    } else {
      // Start from the smallest required storage.
      ComponentId smallest = spec.with[0];
      for (ComponentId id : spec.with)
        if (storages_[id]->size() < storages_[smallest]->size())
          smallest = id;
      candidates = storages_[smallest]->dense_entities();
    }
    for (Entity e : candidates) {
      if (!alive(e)) continue;
      bool ok = true;
      for (ComponentId id : spec.with)
        if (!storages_[id]->has(e.index)) { ok = false; break; }
      if (ok)
        for (ComponentId id : spec.without)
          if (storages_[id]->has(e.index)) { ok = false; break; }
      if (ok) out.entities.push_back(e);
    }
    std::sort(out.entities.begin(), out.entities.end(),
              [](Entity a, Entity b) { return a.index < b.index; });
    return out;
  }

  // --- hierarchy --------------------------------------------------
  EcsError set_parent(Entity child, Entity parent) {
    if (!alive(child) || !alive(parent)) return EcsError::StaleEntity;
    // Walk up from parent; reaching child would close a cycle.
    Entity cur = parent;
    while (cur.valid()) {
      if (cur == child) return EcsError::HierarchyCycle;
      const Parent* p = get<Parent>(cur);
      cur = p ? p->parent : kNullEntity;
    }
    return upsert<Parent>(child, Parent{parent});
  }
  EcsError clear_parent(Entity child) { return remove<Parent>(child); }
  Entity parent_of(Entity child) const {
    const Parent* p = get<Parent>(child);
    return p ? p->parent : kNullEntity;
  }
  std::vector<Entity> children_of(Entity parent) const {
    std::vector<Entity> out;
    if (!alive(parent)) return out;
    const auto* set = set_for<Parent>();
    if (!set) return out;
    for (Entity e : set->dense_entities()) {
      const Parent* p = get<Parent>(e);
      if (p && p->parent == parent && alive(e)) out.push_back(e);
    }
    std::sort(out.begin(), out.end(),
              [](Entity a, Entity b) { return a.index < b.index; });
    return out;
  }
  // Breadth-first, children in index order per level.
  std::vector<Entity> descendants_of(Entity root) const {
    std::vector<Entity> out;
    std::vector<Entity> frontier = children_of(root);
    while (!frontier.empty()) {
      std::vector<Entity> next;
      for (Entity e : frontier) {
        out.push_back(e);
        std::vector<Entity> kids = children_of(e);
        next.insert(next.end(), kids.begin(), kids.end());
      }
      frontier = std::move(next);
    }
    return out;
  }
  // Destroys descendants (deepest first) then root. Returns the
  // destroyed list in destruction order; empty on stale root.
  std::vector<Entity> destroy_subtree(Entity root) {
    std::vector<Entity> destroyed;
    if (!alive(root)) return destroyed;
    std::vector<Entity> desc = descendants_of(root);
    for (auto it = desc.rbegin(); it != desc.rend(); ++it) {
      if (destroy(*it) == EcsError::None) destroyed.push_back(*it);
    }
    if (destroy(root) == EcsError::None) destroyed.push_back(root);
    return destroyed;
  }

 private:
  template <typename T>
  detail::SparseSet<T>* set_for() {
    const ComponentId id = component_id<T>();
    if (id == kInvalidComponent) return nullptr;
    return static_cast<detail::SparseSet<T>*>(storages_[id].get());
  }
  template <typename T>
  const detail::SparseSet<T>* set_for() const {
    const ComponentId id = component_id<T>();
    if (id == kInvalidComponent) return nullptr;
    return static_cast<const detail::SparseSet<T>*>(storages_[id].get());
  }
  template <typename T>
  std::vector<Entity> tick_filter(std::uint64_t since, bool added) const {
    std::vector<Entity> out;
    const ComponentId id = component_id<T>();
    if (id == kInvalidComponent) return out;
    const auto& storage = storages_[id];
    for (Entity e : storage->dense_entities()) {
      if (!alive(e)) continue;
      const std::uint64_t t = added ? storage->added_tick(e.index)
                                    : storage->changed_tick(e.index);
      if (t > since) out.push_back(e);
    }
    std::sort(out.begin(), out.end(),
              [](Entity a, Entity b) { return a.index < b.index; });
    return out;
  }

  std::vector<std::unique_ptr<detail::StorageBase>> storages_;
  std::vector<std::string> names_;
  std::unordered_map<std::type_index, ComponentId> by_type_;
  std::unordered_map<std::string, ComponentId> by_name_;
  std::vector<std::uint32_t> generations_;
  std::vector<bool> alive_;
  std::vector<std::uint32_t> free_;
  std::size_t alive_count_ = 0;
  std::uint64_t tick_ = 0;
  std::vector<RemovedRecord> removed_;
};

// Deferred structural changes: record during query iteration,
// apply afterwards in recorded order. Each command's error is
// reported by description; one failure does not stop the rest.
class CommandBuffer {
 public:
  struct ApplyResult {
    std::size_t applied = 0;
    std::vector<std::pair<std::string, EcsError>> errors;
  };

  void defer_destroy(Entity e) {
    push("destroy", [e](World& w) { return w.destroy(e); });
  }
  template <typename T>
  void defer_emplace(Entity e, T value) {
    push("emplace", [e, value = std::move(value)](World& w) mutable {
      return w.emplace<T>(e, std::move(value));
    });
  }
  template <typename T>
  void defer_remove(Entity e) {
    push("remove", [e](World& w) { return w.remove<T>(e); });
  }
  // Entity is created at apply time and handed to the callback,
  // which typically emplaces its initial components.
  void defer_spawn(std::function<void(World&, Entity)> init) {
    push("spawn", [init = std::move(init)](World& w) {
      Entity e = w.create();
      if (init) init(w, e);
      return EcsError::None;
    });
  }
  void defer_custom(std::string description,
                    std::function<EcsError(World&)> fn) {
    push(std::move(description), std::move(fn));
  }

  std::size_t pending() const { return commands_.size(); }

  ApplyResult apply(World& world) {
    ApplyResult result;
    for (auto& cmd : commands_) {
      const EcsError err = cmd.second(world);
      if (err == EcsError::None) {
        ++result.applied;
      } else {
        result.errors.emplace_back(cmd.first, err);
      }
    }
    commands_.clear();
    return result;
  }

 private:
  void push(std::string desc, std::function<EcsError(World&)> fn) {
    commands_.emplace_back(std::move(desc), std::move(fn));
  }
  std::vector<std::pair<std::string, std::function<EcsError(World&)>>>
      commands_;
};

// --- system schedule ---------------------------------------------
struct SystemDesc {
  std::string name;
  std::vector<ComponentId> reads;
  std::vector<ComponentId> writes;
  std::vector<std::string> after;  // explicit ordering edges
};

struct ScheduleConflict {
  std::string first;
  std::string second;
  ComponentId component = kInvalidComponent;
};

struct ScheduleResult {
  EcsError error = EcsError::None;
  // Systems within one stage have no read/write conflict and no
  // ordering edge between them, so a caller may run a stage's
  // systems in parallel. Stage order respects `after` edges and
  // registration order. Conflicts are resolved by staging, and
  // also reported here by name.
  std::vector<std::vector<std::string>> stages;
  std::vector<ScheduleConflict> conflicts;
};

class ScheduleBuilder {
 public:
  EcsError add_system(SystemDesc desc) {
    if (desc.name.empty()) return EcsError::InvalidName;
    if (index_of_.count(desc.name)) return EcsError::DuplicateSystemName;
    index_of_[desc.name] = systems_.size();
    systems_.push_back(std::move(desc));
    return EcsError::None;
  }

  ScheduleResult build() const {
    ScheduleResult out;
    const std::size_t n = systems_.size();
    for (const auto& s : systems_) {
      for (const std::string& dep : s.after) {
        if (!index_of_.count(dep)) {
          out.error = EcsError::UnknownSystemDependency;
          return out;
        }
      }
    }
    // Topological order (Kahn), registration order tie-break.
    std::vector<std::size_t> indegree(n, 0);
    std::vector<std::vector<std::size_t>> edges(n);
    for (std::size_t i = 0; i < n; ++i) {
      for (const std::string& dep : systems_[i].after) {
        edges[index_of_.at(dep)].push_back(i);
        ++indegree[i];
      }
    }
    std::vector<std::size_t> order;
    std::vector<bool> done(n, false);
    while (order.size() < n) {
      std::size_t pick = n;
      for (std::size_t i = 0; i < n; ++i) {
        if (!done[i] && indegree[i] == 0) { pick = i; break; }
      }
      if (pick == n) {
        out.error = EcsError::CyclicSystemDependency;
        return out;
      }
      done[pick] = true;
      order.push_back(pick);
      for (std::size_t next : edges[pick]) --indegree[next];
    }
    // Conflict pairs (write vs read-or-write, either direction).
    auto contains = [](const std::vector<ComponentId>& v, ComponentId id) {
      return std::find(v.begin(), v.end(), id) != v.end();
    };
    std::vector<std::vector<bool>> conflict(n, std::vector<bool>(n, false));
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = i + 1; j < n; ++j) {
        bool any = false;
        auto scan = [&](const std::vector<ComponentId>& writes,
                        const std::vector<ComponentId>& other) {
          for (ComponentId id : writes) {
            if (contains(other, id)) {
              out.conflicts.push_back(
                  ScheduleConflict{systems_[i].name, systems_[j].name, id});
              any = true;
            }
          }
        };
        scan(systems_[i].writes, systems_[j].reads);
        scan(systems_[i].writes, systems_[j].writes);
        scan(systems_[j].writes, systems_[i].reads);
        conflict[i][j] = conflict[j][i] = any;
      }
    }
    // Greedy staging in topological order: a system lands after
    // every `after` predecessor and after every earlier system it
    // conflicts with. Conservative (may over-serialize chains of
    // conflicts) but always conflict-free within a stage.
    std::vector<std::size_t> stage_of(n, 0);
    std::size_t max_stage = 0;
    for (std::size_t pos = 0; pos < order.size(); ++pos) {
      const std::size_t i = order[pos];
      std::size_t stage = 0;
      for (const std::string& dep : systems_[i].after)
        stage = std::max(stage, stage_of[index_of_.at(dep)] + 1);
      for (std::size_t earlier = 0; earlier < pos; ++earlier) {
        const std::size_t j = order[earlier];
        if (conflict[i][j]) stage = std::max(stage, stage_of[j] + 1);
      }
      stage_of[i] = stage;
      max_stage = std::max(max_stage, stage);
    }
    if (n > 0) {
      out.stages.resize(max_stage + 1);
      for (std::size_t i : order) out.stages[stage_of[i]].push_back(systems_[i].name);
    }
    return out;
  }

 private:
  std::vector<SystemDesc> systems_;
  std::unordered_map<std::string, std::size_t> index_of_;
};

}  // namespace wf::ecs
