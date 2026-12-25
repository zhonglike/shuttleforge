// WF-M7-002 game logic layer implementation. See logic.h.

#include "weftforge/framework/logic.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <sstream>

namespace wf::framework {
namespace {

bool value_matches(LogicFieldType type, const LogicValue& value) {
  switch (type) {
    case LogicFieldType::F64: return std::holds_alternative<double>(value);
    case LogicFieldType::I64: return std::holds_alternative<std::int64_t>(value);
    case LogicFieldType::Bool: return std::holds_alternative<bool>(value);
    case LogicFieldType::String: return std::holds_alternative<std::string>(value);
  }
  return false;
}

bool as_double(const LogicValue& v, double* out) {
  if (const auto* d = std::get_if<double>(&v)) { *out = *d; return true; }
  if (const auto* i = std::get_if<std::int64_t>(&v)) {
    *out = static_cast<double>(*i);
    return true;
  }
  return false;
}

bool compare(RuleOp op, const LogicValue& lhs, const LogicValue& rhs) {
  double a = 0, b = 0;
  if (as_double(lhs, &a) && as_double(rhs, &b)) {
    switch (op) {
      case RuleOp::Less: return a < b;
      case RuleOp::LessEq: return a <= b;
      case RuleOp::Greater: return a > b;
      case RuleOp::GreaterEq: return a >= b;
      case RuleOp::Equal: return a == b;
      case RuleOp::NotEqual: return a != b;
    }
  }
  if (op == RuleOp::Equal) return lhs == rhs;
  if (op == RuleOp::NotEqual) return lhs != rhs;
  return false;
}

std::string escape_string(const std::string& s) {
  std::string out;
  for (char c : s) {
    if (c == '\\' || c == '"') out += '\\';
    if (c == '\n') { out += "\\n"; continue; }
    out += c;
  }
  return out;
}

std::string value_to_text(const LogicValue& v) {
  if (const auto* d = std::get_if<double>(&v)) {
    char buf[40];
    std::snprintf(buf, sizeof(buf), "%.17g", *d);
    return std::string("f:") + buf;
  }
  if (const auto* i = std::get_if<std::int64_t>(&v)) return "i:" + std::to_string(*i);
  if (const auto* b = std::get_if<bool>(&v)) return *b ? "b:1" : "b:0";
  return "s:\"" + escape_string(std::get<std::string>(v)) + "\"";
}

Result<LogicValue> value_from_text(const std::string& text) {
  if (text.size() < 2 || text[1] != ':')
    return make_error(ErrorCode::ParseError, "logic value missing type tag: " + text);
  const std::string body = text.substr(2);
  switch (text[0]) {
    case 'f': {
      double d = 0;
      const auto r = std::from_chars(body.data(), body.data() + body.size(), d);
      if (r.ec != std::errc() || r.ptr != body.data() + body.size())
        return make_error(ErrorCode::ParseError, "bad logic f64 value: " + text);
      return LogicValue(d);
    }
    case 'i': {
      std::int64_t i = 0;
      const auto r = std::from_chars(body.data(), body.data() + body.size(), i);
      if (r.ec != std::errc() || r.ptr != body.data() + body.size())
        return make_error(ErrorCode::ParseError, "bad logic i64 value: " + text);
      return LogicValue(i);
    }
    case 'b':
      if (body == "1") return LogicValue(true);
      if (body == "0") return LogicValue(false);
      return make_error(ErrorCode::ParseError, "bad logic bool value: " + text);
    case 's': {
      if (body.size() < 2 || body.front() != '"' || body.back() != '"')
        return make_error(ErrorCode::ParseError, "bad logic string value: " + text);
      std::string out;
      for (std::size_t i = 1; i + 1 < body.size(); ++i) {
        if (body[i] == '\\' && i + 2 < body.size()) {
          ++i;
          out += (body[i] == 'n') ? '\n' : body[i];
        } else {
          out += body[i];
        }
      }
      return LogicValue(out);
    }
    default:
      return make_error(ErrorCode::ParseError, "unknown logic value tag: " + text);
  }
}

}  // namespace

const char* to_string(LogicFieldType type) {
  switch (type) {
    case LogicFieldType::F64: return "f64";
    case LogicFieldType::I64: return "i64";
    case LogicFieldType::Bool: return "bool";
    case LogicFieldType::String: return "string";
  }
  return "unknown";
}

const ComponentSchema* LogicWorld::find_schema(const std::string& name) const {
  for (const auto& s : schemas_)
    if (s.name == name) return &s;
  return nullptr;
}

bool LogicWorld::has_component_schema(const std::string& name) const {
  return find_schema(name) != nullptr;
}

Status LogicWorld::register_component(ComponentSchema schema) {
  if (schema.name.empty())
    return make_error(ErrorCode::InvalidArgument, "component schema name empty");
  if (find_schema(schema.name))
    return make_error(ErrorCode::AlreadyExists,
                      "component schema already registered: " + schema.name);
  for (std::size_t i = 0; i < schema.fields.size(); ++i) {
    const auto& f = schema.fields[i];
    if (f.name.empty())
      return make_error(ErrorCode::InvalidArgument,
                        "field name empty in component " + schema.name);
    if (!value_matches(f.type, f.default_value))
      return make_error(ErrorCode::InvalidArgument,
                        "default value type mismatch: " + schema.name + "." + f.name);
    for (std::size_t j = i + 1; j < schema.fields.size(); ++j)
      if (schema.fields[j].name == f.name)
        return make_error(ErrorCode::AlreadyExists,
                          "duplicate field: " + schema.name + "." + f.name);
  }
  schemas_.push_back(std::move(schema));
  return Status();
}

EntityId LogicWorld::create_entity() {
  std::uint32_t index;
  if (!free_slots_.empty()) {
    index = free_slots_.back();
    free_slots_.pop_back();
  } else {
    index = static_cast<std::uint32_t>(slots_.size());
    slots_.emplace_back();
  }
  EntitySlot& slot = slots_[index];
  slot.alive = true;
  slot.components.clear();
  return EntityId{index, slot.generation};
}

Status LogicWorld::check_entity(EntityId entity) const {
  if (!entity.valid() || entity.index >= slots_.size() ||
      !slots_[entity.index].alive ||
      slots_[entity.index].generation != entity.generation)
    return make_error(ErrorCode::NotFound,
                      "stale or unknown entity handle index=" +
                          std::to_string(entity.index) + " generation=" +
                          std::to_string(entity.generation));
  return Status();
}

bool LogicWorld::alive(EntityId entity) const { return check_entity(entity).ok(); }

std::size_t LogicWorld::entity_count() const {
  std::size_t n = 0;
  for (const auto& s : slots_) n += s.alive ? 1 : 0;
  return n;
}

Status LogicWorld::destroy_entity(EntityId entity) {
  Status st = check_entity(entity);
  if (!st.ok()) return st;
  EntitySlot& slot = slots_[entity.index];
  slot.alive = false;
  slot.components.clear();
  ++slot.generation;  // outstanding handles become stale
  free_slots_.push_back(entity.index);
  return Status();
}

LogicWorld::ComponentInstance* LogicWorld::find_instance(EntitySlot& slot,
                                                          const std::string& name) {
  for (auto& c : slot.components)
    if (schemas_[c.schema].name == name) return &c;
  return nullptr;
}
const LogicWorld::ComponentInstance* LogicWorld::find_instance(
    const EntitySlot& slot, const std::string& name) const {
  for (const auto& c : slot.components)
    if (schemas_[c.schema].name == name) return &c;
  return nullptr;
}

Status LogicWorld::add_component(EntityId entity, const std::string& component) {
  Status st = check_entity(entity);
  if (!st.ok()) return st;
  const ComponentSchema* schema = find_schema(component);
  if (!schema)
    return make_error(ErrorCode::NotFound, "unknown component schema: " + component);
  EntitySlot& slot = slots_[entity.index];
  if (find_instance(slot, component))
    return make_error(ErrorCode::AlreadyExists,
                      "entity already has component: " + component);
  ComponentInstance inst;
  inst.schema = static_cast<std::size_t>(schema - schemas_.data());
  for (const auto& f : schema->fields) inst.values.push_back(f.default_value);
  slot.components.push_back(std::move(inst));
  return Status();
}

Status LogicWorld::remove_component(EntityId entity, const std::string& component) {
  Status st = check_entity(entity);
  if (!st.ok()) return st;
  EntitySlot& slot = slots_[entity.index];
  for (auto it = slot.components.begin(); it != slot.components.end(); ++it) {
    if (schemas_[it->schema].name == component) {
      slot.components.erase(it);
      return Status();
    }
  }
  return make_error(ErrorCode::NotFound, "entity lacks component: " + component);
}

bool LogicWorld::has_component(EntityId entity, const std::string& component) const {
  return alive(entity) && find_instance(slots_[entity.index], component) != nullptr;
}

Status LogicWorld::set_field(EntityId entity, const std::string& component,
                             const std::string& field, LogicValue value) {
  Status st = check_entity(entity);
  if (!st.ok()) return st;
  ComponentInstance* inst = find_instance(slots_[entity.index], component);
  if (!inst)
    return make_error(ErrorCode::NotFound, "entity lacks component: " + component);
  const ComponentSchema& schema = schemas_[inst->schema];
  for (std::size_t i = 0; i < schema.fields.size(); ++i) {
    if (schema.fields[i].name == field) {
      if (!value_matches(schema.fields[i].type, value))
        return make_error(ErrorCode::InvalidArgument,
                          "field type mismatch: " + component + "." + field +
                              " expects " + to_string(schema.fields[i].type));
      inst->values[i] = std::move(value);
      return Status();
    }
  }
  return make_error(ErrorCode::NotFound, "unknown field: " + component + "." + field);
}

Result<LogicValue> LogicWorld::get_field(EntityId entity, const std::string& component,
                                         const std::string& field) const {
  Status st = check_entity(entity);
  if (!st.ok()) return st.error();
  const ComponentInstance* inst = find_instance(slots_[entity.index], component);
  if (!inst)
    return make_error(ErrorCode::NotFound, "entity lacks component: " + component);
  const ComponentSchema& schema = schemas_[inst->schema];
  for (std::size_t i = 0; i < schema.fields.size(); ++i)
    if (schema.fields[i].name == field) return inst->values[i];
  return make_error(ErrorCode::NotFound, "unknown field: " + component + "." + field);
}

std::vector<EntityId> LogicWorld::query(
    const std::vector<std::string>& components) const {
  std::vector<EntityId> out;
  for (std::uint32_t i = 0; i < slots_.size(); ++i) {
    const EntitySlot& slot = slots_[i];
    if (!slot.alive) continue;
    bool all = true;
    for (const auto& name : components)
      if (!find_instance(slot, name)) { all = false; break; }
    if (all) out.push_back(EntityId{i, slot.generation});
  }
  return out;
}

Status LogicWorld::add_rule(LogicRule rule) {
  auto check_field = [&](const std::string& comp, const std::string& field,
                         const LogicValue* value) -> Status {
    const ComponentSchema* schema = find_schema(comp);
    if (!schema)
      return make_error(ErrorCode::NotFound, "rule references unknown component: " + comp);
    for (const auto& f : schema->fields) {
      if (f.name == field) {
        if (value && !value_matches(f.type, *value))
          return make_error(ErrorCode::InvalidArgument,
                            "rule value type mismatch: " + comp + "." + field);
        return Status();
      }
    }
    return make_error(ErrorCode::NotFound,
                      "rule references unknown field: " + comp + "." + field);
  };
  if (rule.name.empty())
    return make_error(ErrorCode::InvalidArgument, "rule name empty");
  Status st = check_field(rule.component, rule.field, &rule.threshold);
  if (!st.ok()) return st;
  for (const auto& action : rule.actions) {
    if (action.kind == RuleAction::Kind::EmitEvent) {
      if (action.event.empty())
        return make_error(ErrorCode::InvalidArgument, "rule event name empty: " + rule.name);
      continue;
    }
    st = check_field(action.component, action.field, &action.value);
    if (!st.ok()) return st;
  }
  rules_.push_back(std::move(rule));
  return Status();
}

std::vector<LogicEvent> LogicWorld::evaluate_rules() {
  std::vector<LogicEvent> emitted;
  for (const LogicRule& rule : rules_) {
    for (std::uint32_t i = 0; i < slots_.size(); ++i) {
      EntitySlot& slot = slots_[i];
      if (!slot.alive) continue;
      const ComponentInstance* inst = find_instance(slot, rule.component);
      if (!inst) continue;
      const ComponentSchema& schema = schemas_[inst->schema];
      std::size_t field_idx = schema.fields.size();
      for (std::size_t f = 0; f < schema.fields.size(); ++f)
        if (schema.fields[f].name == rule.field) field_idx = f;
      if (field_idx >= schema.fields.size()) continue;  // validated at add_rule
      if (!compare(rule.op, inst->values[field_idx], rule.threshold)) continue;
      const EntityId entity{i, slot.generation};
      for (const RuleAction& action : rule.actions) {
        if (action.kind == RuleAction::Kind::EmitEvent) {
          LogicEvent ev{action.event, entity, rule.name};
          emitted.push_back(ev);
          events_.push_back(ev);
          continue;
        }
        auto current = get_field(entity, action.component, action.field);
        if (!current.ok()) continue;  // entity lacks target component: skip, no fake write
        if (action.kind == RuleAction::Kind::SetField) {
          set_field(entity, action.component, action.field, action.value);
        } else {  // AddField (numeric, validated)
          double cur = 0, delta = 0;
          if (as_double(current.value(), &cur) && as_double(action.value, &delta)) {
            if (std::holds_alternative<std::int64_t>(current.value()))
              set_field(entity, action.component, action.field,
                        LogicValue(static_cast<std::int64_t>(cur + delta)));
            else
              set_field(entity, action.component, action.field, LogicValue(cur + delta));
          }
        }
      }
    }
  }
  return emitted;
}

std::vector<LogicEvent> LogicWorld::drain_events() {
  std::vector<LogicEvent> out = std::move(events_);
  events_.clear();
  return out;
}

std::string LogicWorld::serialize() const {
  std::ostringstream out;
  out << "wf_logic_save " << kLogicSaveSchemaVersion << "\n";
  for (std::uint32_t i = 0; i < slots_.size(); ++i) {
    const EntitySlot& slot = slots_[i];
    if (!slot.alive) continue;
    out << "entity " << i << " " << slot.generation << "\n";
    for (const ComponentInstance& inst : slot.components) {
      const ComponentSchema& schema = schemas_[inst.schema];
      out << "component " << schema.name << "\n";
      for (std::size_t f = 0; f < schema.fields.size(); ++f)
        out << "field " << schema.fields[f].name << " " << value_to_text(inst.values[f])
            << "\n";
    }
  }
  out << "end\n";
  return out.str();
}

Status LogicWorld::deserialize(const std::string& text) {
  std::istringstream in(text);
  std::string line;
  if (!std::getline(in, line))
    return make_error(ErrorCode::ParseError, "empty logic save");
  std::istringstream head(line);
  std::string magic;
  std::uint32_t version = 0;
  if (!(head >> magic >> version) || magic != "wf_logic_save")
    return make_error(ErrorCode::ParseError, "bad logic save header: " + line);
  if (version != kLogicSaveSchemaVersion)
    return make_error(ErrorCode::ParseError,
                      "unsupported logic save schema version " + std::to_string(version) +
                          " (engine " + std::to_string(kLogicSaveSchemaVersion) + ")");

  // Build into a scratch world; commit only on full success so a
  // corrupt save never half-replaces live state.
  LogicWorld scratch;
  scratch.schemas_ = schemas_;
  scratch.rules_ = rules_;
  EntityId current;
  std::string current_component;
  bool saw_end = false;
  while (std::getline(in, line)) {
    if (line.empty()) continue;
    std::istringstream ls(line);
    std::string tag;
    ls >> tag;
    if (tag == "end") { saw_end = true; break; }
    if (tag == "entity") {
      std::uint32_t index = 0, generation = 0;
      if (!(ls >> index >> generation))
        return make_error(ErrorCode::ParseError, "bad entity line: " + line);
      while (scratch.slots_.size() <= index) scratch.slots_.emplace_back();
      EntitySlot& slot = scratch.slots_[index];
      if (slot.alive)
        return make_error(ErrorCode::ParseError,
                          "duplicate entity index in save: " + std::to_string(index));
      slot.alive = true;
      slot.generation = generation;
      slot.components.clear();
      current = EntityId{index, generation};
      current_component.clear();
    } else if (tag == "component") {
      std::string name;
      if (!(ls >> name) || !current.valid())
        return make_error(ErrorCode::ParseError, "bad component line: " + line);
      Status st = scratch.add_component(current, name);
      if (!st.ok()) return st.error();
      current_component = name;
    } else if (tag == "field") {
      std::string name, rest;
      if (!(ls >> name) || current_component.empty())
        return make_error(ErrorCode::ParseError, "bad field line: " + line);
      std::getline(ls, rest);
      const std::size_t pos = rest.find_first_not_of(" \t");
      if (pos == std::string::npos)
        return make_error(ErrorCode::ParseError, "field without value: " + line);
      auto value = value_from_text(rest.substr(pos));
      if (!value.ok()) return value.error();
      Status st = scratch.set_field(current, current_component, name, value.value());
      if (!st.ok()) return st.error();
    } else {
      return make_error(ErrorCode::ParseError, "unknown logic save tag: " + tag);
    }
  }
  if (!saw_end)
    return make_error(ErrorCode::ParseError, "logic save truncated (no end marker)");
  slots_ = std::move(scratch.slots_);
  free_slots_.clear();
  for (std::uint32_t i = 0; i < slots_.size(); ++i)
    if (!slots_[i].alive) free_slots_.push_back(i);
  events_.clear();
  return Status();
}

}  // namespace wf::framework
