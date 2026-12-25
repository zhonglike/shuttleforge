#pragma once

// WEFTFORGE framework: M7 game logic layer (WF-M7-002).
//
// Caliber: Q2 adjudicated WF-M7-BATCH1-REVIEW-001 —
// entity-component + data-driven rules as the base logic
// layer; a script layer is an optional upper layer deferred
// to a later ruling and is NOT a hard dependency here.
//
// Components are schema-described field sets (name + typed
// fields with defaults), so templates define gameplay data
// without engine code changes. Rules are data: a condition
// on a component field of an entity triggers field writes /
// events on the same entity, evaluated in registration
// order over entities in index order (deterministic).
// The world serializes to a versioned text form for the
// save loop; stale entity handles are named rejections,
// never silent aliasing.

#include <cstdint>
#include <string>
#include <variant>
#include <vector>

#include "weftforge/core/result.h"

namespace wf::framework {

using LogicValue = std::variant<double, std::int64_t, bool, std::string>;

enum class LogicFieldType : std::uint32_t { F64 = 0, I64 = 1, Bool = 2, String = 3 };
const char* to_string(LogicFieldType type);

struct LogicFieldSchema {
  std::string name;
  LogicFieldType type = LogicFieldType::F64;
  LogicValue default_value = 0.0;
};

struct ComponentSchema {
  std::string name;  // e.g. "health", "transform2d"
  std::vector<LogicFieldSchema> fields;
};

struct EntityId {
  std::uint32_t index = 0xFFFFFFFFu;
  std::uint32_t generation = 0;
  bool operator==(const EntityId& o) const {
    return index == o.index && generation == o.generation;
  }
  bool valid() const { return index != 0xFFFFFFFFu; }
};

enum class RuleOp : std::uint32_t { Less = 0, LessEq, Greater, GreaterEq, Equal, NotEqual };

struct RuleAction {
  enum class Kind : std::uint32_t { SetField = 0, AddField = 1, EmitEvent = 2 };
  Kind kind = Kind::SetField;
  std::string component;  // Set/Add target component
  std::string field;      // Set/Add target field
  LogicValue value = 0.0; // Set value / Add delta (numeric)
  std::string event;      // EmitEvent name
};

// Data-driven rule: when `component.field <op> threshold`
// holds for an entity, apply actions to that entity.
// Numeric comparison for F64/I64; Equal/NotEqual also for
// Bool/String.
struct LogicRule {
  std::string name;
  std::string component;
  std::string field;
  RuleOp op = RuleOp::LessEq;
  LogicValue threshold = 0.0;
  std::vector<RuleAction> actions;
};

struct LogicEvent {
  std::string name;
  EntityId entity;
  std::string rule;
};

class LogicWorld {
 public:
  // Schema registration. Duplicate names / duplicate field
  // names / default-value type mismatch are named rejections.
  Status register_component(ComponentSchema schema);
  bool has_component_schema(const std::string& name) const;
  std::size_t component_schema_count() const { return schemas_.size(); }

  EntityId create_entity();
  Status destroy_entity(EntityId entity);  // stale handle: named rejection
  bool alive(EntityId entity) const;
  std::size_t entity_count() const;

  // Component instance ops (defaults applied on add).
  Status add_component(EntityId entity, const std::string& component);
  Status remove_component(EntityId entity, const std::string& component);
  bool has_component(EntityId entity, const std::string& component) const;
  Status set_field(EntityId entity, const std::string& component,
                   const std::string& field, LogicValue value);
  Result<LogicValue> get_field(EntityId entity, const std::string& component,
                               const std::string& field) const;

  // Entities having all listed components, index order.
  std::vector<EntityId> query(const std::vector<std::string>& components) const;

  Status add_rule(LogicRule rule);  // validated against schemas
  std::size_t rule_count() const { return rules_.size(); }
  // One deterministic evaluation pass; returns events emitted
  // (also queued for drain_events). Actions apply immediately,
  // later rules in the same pass observe earlier writes.
  std::vector<LogicEvent> evaluate_rules();
  std::vector<LogicEvent> drain_events();

  // Versioned text serialization (save loop). Schema
  // definitions are NOT embedded: the loading side registers
  // the same schemas first (template metadata contract);
  // unknown component/field or type mismatch on load is a
  // named ParseError, never a silent drop.
  static constexpr std::uint32_t kLogicSaveSchemaVersion = 1;
  std::string serialize() const;
  Status deserialize(const std::string& text);  // replaces world contents

 private:
  struct ComponentInstance {
    std::size_t schema = 0;
    std::vector<LogicValue> values;  // parallel to schema fields
  };
  struct EntitySlot {
    std::uint32_t generation = 0;
    bool alive = false;
    std::vector<ComponentInstance> components;
  };
  const ComponentSchema* find_schema(const std::string& name) const;
  ComponentInstance* find_instance(EntitySlot& slot, const std::string& name);
  const ComponentInstance* find_instance(const EntitySlot& slot,
                                         const std::string& name) const;
  Status check_entity(EntityId entity) const;

  std::vector<ComponentSchema> schemas_;
  std::vector<EntitySlot> slots_;
  std::vector<std::uint32_t> free_slots_;
  std::vector<LogicRule> rules_;
  std::vector<LogicEvent> events_;
};

}  // namespace wf::framework
