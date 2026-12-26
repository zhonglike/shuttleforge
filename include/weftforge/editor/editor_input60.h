#pragma once

// Shuttleforge editor step 10 (sixtieth cut,
// 2026-12-26): input mapping editor, data layer.
// Actions (button or analog axis, with deadzone,
// sensitivity and inversion) and key bindings are
// validated field by field; every illegal value is
// refused by name with the action/key involved, never
// clamped silently. One key driving several actions is
// a named conflict unless every binding on that key is
// explicitly marked shared. Map mutations are
// transactional: a refused add/remove/rebind leaves
// the document untouched. The map serializes to a
// deterministic text form and round-trips exactly.
// Header-only; real-window panel rendering and real
// input devices NOT_VERIFIED.

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace wf::editor::input60 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealInputVerified = false;
inline constexpr std::size_t kMaxActions = 512;
inline constexpr std::size_t kMaxBindings = 2048;
inline constexpr std::size_t kMaxBindingsPerAction = 16;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr double kMaxDeadzone = 0.95;
inline constexpr double kMaxSensitivity = 10.0;
inline constexpr double kMaxBindingScale = 4.0;
inline constexpr std::uint32_t kCurrentVersion = 1;

enum class ActionKind { Button, Axis };

inline const char* action_kind_name(ActionKind kind) {
  switch (kind) {
    case ActionKind::Button: return "button";
    case ActionKind::Axis: return "axis";
  }
  return "?";
}

struct InputAction {
  std::string id;
  ActionKind kind = ActionKind::Button;
  // Axis shaping. Stored (and range-checked) for
  // buttons too, so switching kind never surfaces a
  // stored illegal value.
  double deadzone = 0.1;     // 0 .. kMaxDeadzone
  double sensitivity = 1.0;  // (0 .. kMaxSensitivity]
  bool invert = false;
  bool operator==(const InputAction& o) const {
    return id == o.id && kind == o.kind &&
           deadzone == o.deadzone &&
           sensitivity == o.sensitivity && invert == o.invert;
  }
};

struct KeyBinding {
  std::string action_id;
  // Device key token, e.g. "KeyW", "Space", "MouseLeft",
  // "GamepadButtonSouth", "LeftStickX".
  std::string key;
  // Axis bindings scale the raw value (sign flips the
  // direction); button bindings must keep scale == 1.
  double scale = 1.0;
  // Explicit opt-in to sharing this key with other
  // actions; a shared key needs the mark on every
  // binding that uses it.
  bool allow_shared = false;
  bool operator==(const KeyBinding& o) const {
    return action_id == o.action_id && key == o.key &&
           scale == o.scale && allow_shared == o.allow_shared;
  }
};

struct InputMap {
  std::vector<InputAction> actions;
  std::vector<KeyBinding> bindings;
  const InputAction* find_action(const std::string& id) const {
    for (const InputAction& action : actions)
      if (action.id == id) return &action;
    return nullptr;
  }
  std::vector<KeyBinding> bindings_for(
      const std::string& action_id) const {
    std::vector<KeyBinding> out;
    for (const KeyBinding& binding : bindings)
      if (binding.action_id == action_id) out.push_back(binding);
    return out;
  }
  std::vector<std::string> actions_for_key(
      const std::string& key) const {
    std::vector<std::string> out;
    for (const KeyBinding& binding : bindings)
      if (binding.key == key) out.push_back(binding.action_id);
    return out;
  }
  bool operator==(const InputMap& o) const {
    return actions == o.actions && bindings == o.bindings;
  }
};

struct KeyConflict {
  std::string key;
  // Distinct actions bound to the key, in binding order.
  std::vector<std::string> action_ids;
};

namespace detail {
inline bool valid_token(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline std::string num(double v) {
  char buf[40];
  std::snprintf(buf, sizeof(buf), "%.6g", v);
  return buf;
}
inline std::string num_exact(double v) {
  char buf[40];
  std::snprintf(buf, sizeof(buf), "%.17g", v);
  return buf;
}
}  // namespace detail

inline std::string validate_action(const InputAction& action) {
  if (!detail::valid_token(action.id))
    return "InputActionIdInvalid:id=" + action.id;
  const std::string where = "id=" + action.id;
  if (!std::isfinite(action.deadzone))
    return "InputDeadzoneNotFinite:" + where;
  if (action.deadzone < 0.0 || action.deadzone > kMaxDeadzone)
    return "InputDeadzoneOutOfRange:" + where + ":value=" +
           detail::num(action.deadzone) + ":range=0.." +
           detail::num(kMaxDeadzone);
  if (!std::isfinite(action.sensitivity))
    return "InputSensitivityNotFinite:" + where;
  if (action.sensitivity <= 0.0 ||
      action.sensitivity > kMaxSensitivity)
    return "InputSensitivityOutOfRange:" + where +
           ":value=" + detail::num(action.sensitivity) +
           ":range=(0.." + detail::num(kMaxSensitivity) + "]";
  return "";
}

// Validate one binding in isolation (action existence,
// duplicates and key conflicts are map-level checks).
inline std::string validate_binding(const KeyBinding& binding) {
  if (!detail::valid_token(binding.action_id))
    return "InputBindingActionInvalid:action_id=" +
           binding.action_id;
  if (!detail::valid_token(binding.key))
    return "InputBindingKeyInvalid:action_id=" +
           binding.action_id + ":key=" + binding.key;
  const std::string where =
      "action_id=" + binding.action_id + ":key=" + binding.key;
  if (!std::isfinite(binding.scale))
    return "InputBindingScaleNotFinite:" + where;
  if (binding.scale == 0.0 ||
      binding.scale < -kMaxBindingScale ||
      binding.scale > kMaxBindingScale)
    return "InputBindingScaleOutOfRange:" + where +
           ":value=" + detail::num(binding.scale) +
           ":range=[-" + detail::num(kMaxBindingScale) +
           ".." + detail::num(kMaxBindingScale) + "] nonzero";
  return "";
}

// Every key bound to more than one distinct action
// without the shared mark on all of its bindings.
inline std::vector<KeyConflict> find_conflicts(
    const InputMap& map) {
  std::vector<KeyConflict> conflicts;
  for (std::size_t i = 0; i < map.bindings.size(); ++i) {
    const std::string& key = map.bindings[i].key;
    bool seen_key = false;
    for (std::size_t j = 0; j < i; ++j)
      if (map.bindings[j].key == key) seen_key = true;
    if (seen_key) continue;
    KeyConflict conflict;
    conflict.key = key;
    bool all_shared = true;
    for (const KeyBinding& binding : map.bindings) {
      if (binding.key != key) continue;
      if (!binding.allow_shared) all_shared = false;
      bool listed = false;
      for (const std::string& id : conflict.action_ids)
        if (id == binding.action_id) listed = true;
      if (!listed)
        conflict.action_ids.push_back(binding.action_id);
    }
    if (conflict.action_ids.size() > 1 && !all_shared)
      conflicts.push_back(conflict);
  }
  return conflicts;
}

inline std::string conflict_error(const KeyConflict& conflict) {
  std::string actions;
  for (std::size_t i = 0; i < conflict.action_ids.size(); ++i) {
    if (i > 0) actions += ",";
    actions += conflict.action_ids[i];
  }
  return "InputKeyConflict:key=" + conflict.key +
         ":actions=" + actions;
}

// Whole-map validation: caps, duplicate actions,
// binding references, per-action binding cap, duplicate
// bindings, button scale, and key conflicts.
inline std::string validate_map(const InputMap& map) {
  if (map.actions.size() > kMaxActions)
    return "InputActionCountInvalid:count=" +
           std::to_string(map.actions.size()) + ":max=" +
           std::to_string(kMaxActions);
  if (map.bindings.size() > kMaxBindings)
    return "InputBindingCountInvalid:count=" +
           std::to_string(map.bindings.size()) + ":max=" +
           std::to_string(kMaxBindings);
  for (std::size_t i = 0; i < map.actions.size(); ++i) {
    const std::string err = validate_action(map.actions[i]);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < map.actions.size(); ++j)
      if (map.actions[j].id == map.actions[i].id)
        return "InputActionIdDuplicate:id=" +
               map.actions[i].id;
  }
  for (std::size_t i = 0; i < map.bindings.size(); ++i) {
    const KeyBinding& binding = map.bindings[i];
    const std::string err = validate_binding(binding);
    if (!err.empty()) return err;
    const InputAction* action =
        map.find_action(binding.action_id);
    if (action == nullptr)
      return "InputBindingActionDangling:action_id=" +
             binding.action_id + ":key=" + binding.key;
    if (action->kind == ActionKind::Button &&
        binding.scale != 1.0)
      return "InputButtonBindingScaleInvalid:action_id=" +
             binding.action_id + ":key=" + binding.key +
             ":scale=" + detail::num(binding.scale);
    std::size_t per_action = 0;
    for (const KeyBinding& other : map.bindings)
      if (other.action_id == binding.action_id) ++per_action;
    if (per_action > kMaxBindingsPerAction)
      return "InputBindingsPerActionInvalid:action_id=" +
             binding.action_id +
             ":count=" + std::to_string(per_action) +
             ":max=" + std::to_string(kMaxBindingsPerAction);
    for (std::size_t j = i + 1; j < map.bindings.size(); ++j)
      if (map.bindings[j].action_id == binding.action_id &&
          map.bindings[j].key == binding.key)
        return "InputBindingDuplicate:action_id=" +
               binding.action_id + ":key=" + binding.key;
  }
  const std::vector<KeyConflict> conflicts =
      find_conflicts(map);
  if (!conflicts.empty()) return conflict_error(conflicts[0]);
  return "";
}

// Transactional mutations: validate the would-be map
// first; on refusal the document is left untouched.
inline std::string add_action(InputMap* map,
                              const InputAction& action) {
  InputMap next = *map;
  next.actions.push_back(action);
  const std::string err = validate_map(next);
  if (!err.empty()) return err;
  *map = next;
  return "";
}
inline std::string add_binding(InputMap* map,
                               const KeyBinding& binding) {
  InputMap next = *map;
  next.bindings.push_back(binding);
  const std::string err = validate_map(next);
  if (!err.empty()) return err;
  *map = next;
  return "";
}
inline std::string update_action(InputMap* map,
                                 const InputAction& action) {
  InputMap next = *map;
  bool found = false;
  for (InputAction& entry : next.actions)
    if (entry.id == action.id) {
      entry = action;
      found = true;
    }
  if (!found) return "InputActionUnknown:id=" + action.id;
  const std::string err = validate_map(next);
  if (!err.empty()) return err;
  *map = next;
  return "";
}
// Removing an action that still has bindings is refused
// by name; remove its bindings first.
inline std::string remove_action(InputMap* map,
                                 const std::string& id) {
  if (map->find_action(id) == nullptr)
    return "InputActionUnknown:id=" + id;
  for (const KeyBinding& binding : map->bindings)
    if (binding.action_id == id)
      return "InputActionInUse:id=" + id +
             ":bound_key=" + binding.key;
  InputMap next = *map;
  std::vector<InputAction> kept;
  for (const InputAction& action : next.actions)
    if (action.id != id) kept.push_back(action);
  next.actions = kept;
  *map = next;
  return "";
}
inline std::string remove_binding(InputMap* map,
                                  const std::string& action_id,
                                  const std::string& key) {
  InputMap next = *map;
  std::vector<KeyBinding> kept;
  bool found = false;
  for (const KeyBinding& binding : next.bindings) {
    if (binding.action_id == action_id && binding.key == key)
      found = true;
    else
      kept.push_back(binding);
  }
  if (!found)
    return "InputBindingUnknown:action_id=" + action_id +
           ":key=" + key;
  next.bindings = kept;
  *map = next;
  return "";
}
// Move one binding to a new key; a conflict at the
// destination refuses and keeps the old key.
inline std::string rebind(InputMap* map,
                          const std::string& action_id,
                          const std::string& old_key,
                          const std::string& new_key) {
  InputMap next = *map;
  bool found = false;
  for (KeyBinding& binding : next.bindings)
    if (binding.action_id == action_id &&
        binding.key == old_key) {
      binding.key = new_key;
      found = true;
    }
  if (!found)
    return "InputBindingUnknown:action_id=" + action_id +
           ":key=" + old_key;
  const std::string err = validate_map(next);
  if (!err.empty()) return err;
  *map = next;
  return "";
}

// Shape a raw axis value: clamp to [-1,1], apply the
// deadzone with rescaling (so the output still reaches
// +-1), then sensitivity and inversion, clamped again.
// Button actions and non-finite input yield NaN (caller
// error), never a silently substituted zero.
inline double apply_axis(const InputAction& action, double raw) {
  if (action.kind != ActionKind::Axis || !std::isfinite(raw))
    return std::nan("");
  double value = raw;
  if (value > 1.0) value = 1.0;
  if (value < -1.0) value = -1.0;
  const double magnitude = std::fabs(value);
  if (magnitude <= action.deadzone) return 0.0;
  const double rescaled =
      (magnitude - action.deadzone) / (1.0 - action.deadzone);
  double shaped = (value < 0.0 ? -rescaled : rescaled) *
                  action.sensitivity;
  if (action.invert) shaped = -shaped;
  if (shaped > 1.0) shaped = 1.0;
  if (shaped < -1.0) shaped = -1.0;
  return shaped;
}

// ---- deterministic text serialization ----------------------------
// shuttleforge-input-map
// version=1
// action <id> kind=button|axis deadzone=<n> sensitivity=<n>
//   invert=0|1
// binding action=<id> key=<key> scale=<n> shared=0|1
// end
// Ids/keys are restricted tokens, so no escaping is
// needed; numbers use %.17g for exact round-trip.

struct SaveResult {
  std::string error;
  std::string text;
  bool ok() const { return error.empty(); }
};

inline SaveResult save_to_text(const InputMap& map) {
  SaveResult out;
  out.error = validate_map(map);
  if (!out.error.empty()) return out;
  out.text = "shuttleforge-input-map\nversion=" +
             std::to_string(kCurrentVersion) + "\n";
  for (const InputAction& action : map.actions) {
    out.text += "action " + action.id + " kind=" +
                action_kind_name(action.kind) +
                " deadzone=" +
                detail::num_exact(action.deadzone) +
                " sensitivity=" +
                detail::num_exact(action.sensitivity) +
                " invert=" + (action.invert ? "1" : "0") + "\n";
  }
  for (const KeyBinding& binding : map.bindings) {
    out.text += "binding action=" + binding.action_id +
                " key=" + binding.key +
                " scale=" + detail::num_exact(binding.scale) +
                " shared=" +
                (binding.allow_shared ? "1" : "0") + "\n";
  }
  out.text += "end\n";
  return out;
}

struct LoadResult {
  std::string error;
  InputMap map;  // empty on refusal, never partial
  bool ok() const { return error.empty(); }
};

namespace detail {
inline std::vector<std::string> split_lines(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t start = 0;
  while (start < text.size()) {
    const std::size_t nl = text.find('\n', start);
    if (nl == std::string::npos) {
      lines.push_back(text.substr(start));
      break;
    }
    lines.push_back(text.substr(start, nl - start));
    start = nl + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t start = 0;
  while (start < line.size()) {
    const std::size_t space = line.find(' ', start);
    if (space == std::string::npos) {
      fields.push_back(line.substr(start));
      break;
    }
    if (space > start)
      fields.push_back(line.substr(start, space - start));
    start = space + 1;
  }
  return fields;
}
// Value of a "name=value" field, or "" when the field
// does not carry that name.
inline std::string field_value(const std::string& field,
                               const char* name) {
  const std::string prefix = std::string(name) + "=";
  if (field.rfind(prefix, 0) != 0) return "";
  return field.substr(prefix.size());
}
inline bool parse_number(const std::string& text, double* out) {
  if (text.empty()) return false;
  char* end = nullptr;
  const double value = std::strtod(text.c_str(), &end);
  if (end == text.c_str() || *end != '\0') return false;
  *out = value;
  return true;
}
inline bool parse_flag(const std::string& text, bool* out) {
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
}  // namespace detail

inline LoadResult load_from_text(const std::string& text) {
  LoadResult out;
  const std::vector<std::string> lines =
      detail::split_lines(text);
  if (lines.empty() || lines[0] != "shuttleforge-input-map") {
    out.error = "InputMapHeaderInvalid";
    return out;
  }
  if (lines.size() < 2 ||
      lines[1].rfind("version=", 0) != 0) {
    out.error = "InputMapVersionMissing";
    return out;
  }
  const std::string version_text = lines[1].substr(8);
  char* end = nullptr;
  const long version =
      std::strtol(version_text.c_str(), &end, 10);
  if (end == version_text.c_str() || *end != '\0' ||
      version < 0) {
    out.error =
        "InputMapVersionInvalid:version=" + version_text;
    return out;
  }
  if (version != static_cast<long>(kCurrentVersion)) {
    out.error = "InputMapVersionUnsupported:version=" +
                version_text;
    return out;
  }
  InputMap map;
  bool saw_end = false;
  for (std::size_t i = 2; i < lines.size(); ++i) {
    const std::string& line = lines[i];
    if (line == "end") {
      saw_end = true;
      if (i + 1 != lines.size())
        out.error = "InputMapParseInvalid:line=" +
                    std::to_string(i + 2);
      break;
    }
    const std::vector<std::string> fields =
        detail::split_fields(line);
    if (!fields.empty() && fields[0] == "action") {
      InputAction action;
      bool parsed = fields.size() == 6;
      if (parsed) {
        action.id = fields[1];
        const std::string kind =
            detail::field_value(fields[2], "kind");
        if (kind == "button")
          action.kind = ActionKind::Button;
        else if (kind == "axis")
          action.kind = ActionKind::Axis;
        else
          parsed = false;
        parsed = parsed &&
                 detail::parse_number(
                     detail::field_value(fields[3], "deadzone"),
                     &action.deadzone) &&
                 detail::parse_number(
                     detail::field_value(fields[4],
                                         "sensitivity"),
                     &action.sensitivity) &&
                 detail::parse_flag(
                     detail::field_value(fields[5], "invert"),
                     &action.invert);
      }
      if (!parsed) {
        out.error = "InputMapParseInvalid:line=" +
                    std::to_string(i + 1);
        return out;
      }
      map.actions.push_back(action);
    } else if (!fields.empty() && fields[0] == "binding") {
      KeyBinding binding;
      bool parsed = fields.size() == 5;
      if (parsed) {
        binding.action_id =
            detail::field_value(fields[1], "action");
        binding.key = detail::field_value(fields[2], "key");
        parsed = !binding.action_id.empty() &&
                 !binding.key.empty() &&
                 detail::parse_number(
                     detail::field_value(fields[3], "scale"),
                     &binding.scale) &&
                 detail::parse_flag(
                     detail::field_value(fields[4], "shared"),
                     &binding.allow_shared);
      }
      if (!parsed) {
        out.error = "InputMapParseInvalid:line=" +
                    std::to_string(i + 1);
        return out;
      }
      map.bindings.push_back(binding);
    } else {
      out.error = "InputMapParseInvalid:line=" +
                  std::to_string(i + 1);
      return out;
    }
  }
  if (!saw_end) {
    out.error = "InputMapTruncated";
    return out;
  }
  if (!out.error.empty()) return out;
  out.error = validate_map(map);
  if (!out.error.empty()) return out;
  out.map = map;
  return out;
}

inline std::string describe_map(const InputMap& map) {
  std::size_t axes = 0;
  for (const InputAction& action : map.actions)
    if (action.kind == ActionKind::Axis) ++axes;
  return "InputMap actions=" +
         std::to_string(map.actions.size()) +
         " axes=" + std::to_string(axes) +
         " bindings=" + std::to_string(map.bindings.size()) +
         " conflicts=" +
         std::to_string(find_conflicts(map).size()) +
         " real_window=NOT_VERIFIED"
         " real_input=NOT_VERIFIED";
}

}  // namespace wf::editor::input60
