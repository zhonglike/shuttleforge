#pragma once

// Shuttleforge editor step: input action / axis
// mapping conflict visualisation data layer
// (one-hundred-forty-eighth cut B group,
// 2026-12-27). The Input Mapping panel (panels78
// draw_input_mapping over input60) authors button /
// axis actions with deadzone, sensitivity and
// inversion plus key bindings, and input60 already
// names a plain same-key conflict, but it has no
// contexts or layers (so the same key in gameplay
// and in ui reads as a clash), no device split
// (keyboard / mouse / gamepad), no modifier chords
// (so a plain key shadowing Ctrl+key is invisible),
// no axis direction (positive / negative / analog,
// so one key driving both ends of one axis is
// invisible), and no way to see unbound actions or
// orphan bindings that reference a removed action.
// This cut adds that data layer as a section of the
// existing Input Mapping panel, below the input60
// editor: it is not a new panel, it is not
// registered, the panel registry stays 68 and the
// i18n table stays 114; the section copy is English
// matching the panel, so the CJK atlas merge (359)
// ripple is zero. editor_app.cpp is unchanged
// (reached through the existing input dispatch; the
// conflict-map state lives in panels78 InputState).
//
// Model: a named context table (unique name, layer
// 0..31 ordering the contexts, a default context
// "gameplay" that always exists and cannot be
// removed), authored actions (button or axis, each
// in one context, deadzone / sensitivity / invert
// like input60), and authored bindings (unique id,
// action id, device keyboard / mouse / gamepad,
// control token, modifier mask Ctrl/Shift/Alt/Meta,
// direction none / positive / negative / analog,
// scale, allow_shared). A binding whose action was
// removed is an orphan row: kept and named, its
// context / layer withheld (-1 / empty), never
// silently reassigned and never guessed into a
// context. load_demo148 seeds a disclosed authored
// example carrying one conflict of each headline
// kind. No device is polled and no binding is
// imported: every row is authored data.
//
// Conflicts are diagnostics, not structural
// invalidity: a state carrying conflicts still
// validates structurally, so conflicts can be
// inspected and healed one edit at a time. Named
// kinds: SameKeySameContext (one device control
// with one modifier mask driving several actions in
// one context; the same key in different contexts
// is not a conflict, and allow_shared on every
// binding in the group exempts it),
// ModifierShadowed (a binding whose modifier mask
// is a strict subset of another binding on the same
// control in the same context fires whenever the
// chord fires, so the chord is shadowed; plain F
// shadows Ctrl+F), AxisPositiveNegativeSameKey
// (one axis action taking both its positive and its
// negative end from the same control),
// DeadzoneOutOfRange / SensitivityOutOfRange
// (finite but illegal shaping values, named with
// value and range), UnboundAction, OrphanBinding,
// DuplicateBinding, DirectionKindMismatch,
// ButtonScaleInvalid and AxisOneSided. Queries:
// bindings_for_key148 answers which actions one
// control drives in one context (a missing context
// withholds by name, orphans excluded and
// disclosed), shape_axis148 shapes a raw value like
// input60 apply_axis (missing / button / illegal
// deadzone or sensitivity withholds by name, never
// a faked zero).
//
// Every edit is transactional: add / remove /
// rename context (default and in-use removal
// refused, rename rewrites its actions in the same
// transaction), set context layer, add / remove
// action (removal orphans its bindings in the same
// transaction, rows kept and named), rename action
// (rewrites its bindings; adopting an orphan
// binding by renaming onto its action id is
// refused), set action kind / context / deadzone /
// sensitivity / invert, add / remove / assign /
// rebind binding and set binding modifiers /
// direction / scale / shared, load demo and clear
// validate a candidate state whole and commit only
// on success. Edits never create a new headline
// conflict: a binding edit that would leave the
// edited binding in a same-key / shadowed /
// axis-positive-negative / duplicate / direction /
// button-scale conflict is refused by that
// conflict's name, an illegal deadzone or
// sensitivity is refused by name, and adding a
// binding for a missing action is refused so edits
// never create orphans (pre-existing authored
// conflicts stand named until healed; healing one
// is never blocked by another). A named refusal
// (duplicate or missing context / action / binding,
// default-context removal, context in use, orphan
// adoption, illegal parameter, capacity, null)
// leaves the state byte-identical (serialize148).
// Serialization is strict text with a strict
// parser: malformed input is refused by name and
// the target state is untouched. A serialized
// orphan binding and a serialized illegal deadzone
// round-trip as the named diagnostics they are.
//
// Honest gaps: real device input NOT_DONE (no
// keyboard, mouse or gamepad is polled, no event
// is read, authored rows only), input persistence
// to disk or project files NOT_DONE (serialize148
// is a canonical in-memory text form, not a saved
// format wired to files); real window, real
// click/drag and GPU rendering NOT_VERIFIED
// (headless injected ImGui IO + CPU rasterisation
// only). A3 is not authorized and no AiPolicy is
// widened here. Header-only; needs the vendored
// ImGui include path for the section render.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"

namespace wf::editor::input148 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInInputPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRealDeviceInputDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredMappingOnly = true;
inline constexpr std::size_t kAppPanelCount148 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
// Same action / binding caps as input60.
inline constexpr std::size_t kMaxContexts148 = 32;
inline constexpr std::size_t kMaxActions148 = 512;
inline constexpr std::size_t kMaxBindings148 = 2048;
inline constexpr std::size_t kMaxBindingsPerAction148 = 16;
inline constexpr std::size_t kMaxIdLen148 = 64;
inline constexpr int kMaxContextLayer148 = 31;
inline constexpr double kMaxDeadzone148 = 0.95;
inline constexpr double kMaxSensitivity148 = 10.0;
inline constexpr double kMaxBindingScale148 = 4.0;
inline constexpr const char* kDefaultContext148 =
    "gameplay";
// Modifier mask bits.
inline constexpr std::uint32_t kModCtrl148 = 1u;
inline constexpr std::uint32_t kModShift148 = 2u;
inline constexpr std::uint32_t kModAlt148 = 4u;
inline constexpr std::uint32_t kModMeta148 = 8u;
inline constexpr std::uint32_t kModKnownMask148 = 15u;

enum class ActionKind148 { Button, Axis };
enum class Device148 { Keyboard, Mouse, Gamepad };
enum class Direction148 { None, Positive, Negative, Analog };
enum class ConflictKind148 {
  SameKeySameContext,
  ModifierShadowed,
  AxisPositiveNegativeSameKey,
  DeadzoneOutOfRange,
  SensitivityOutOfRange,
  UnboundAction,
  OrphanBinding,
  DuplicateBinding,
  DirectionKindMismatch,
  ButtonScaleInvalid,
  AxisOneSided
};

inline const char* action_kind_name148(ActionKind148 kind) {
  switch (kind) {
    case ActionKind148::Button: return "button";
    case ActionKind148::Axis: return "axis";
  }
  return "unknown";
}
inline bool action_kind_from_name148(
    const std::string& name, ActionKind148* kind) {
  if (name == "button")
    *kind = ActionKind148::Button;
  else if (name == "axis")
    *kind = ActionKind148::Axis;
  else
    return false;
  return true;
}
inline const char* device_name148(Device148 device) {
  switch (device) {
    case Device148::Keyboard: return "keyboard";
    case Device148::Mouse: return "mouse";
    case Device148::Gamepad: return "gamepad";
  }
  return "unknown";
}
inline bool device_from_name148(const std::string& name,
                                Device148* device) {
  if (name == "keyboard")
    *device = Device148::Keyboard;
  else if (name == "mouse")
    *device = Device148::Mouse;
  else if (name == "gamepad")
    *device = Device148::Gamepad;
  else
    return false;
  return true;
}
inline const char* direction_name148(Direction148 direction) {
  switch (direction) {
    case Direction148::None: return "none";
    case Direction148::Positive: return "positive";
    case Direction148::Negative: return "negative";
    case Direction148::Analog: return "analog";
  }
  return "unknown";
}
inline bool direction_from_name148(
    const std::string& name, Direction148* direction) {
  if (name == "none")
    *direction = Direction148::None;
  else if (name == "positive")
    *direction = Direction148::Positive;
  else if (name == "negative")
    *direction = Direction148::Negative;
  else if (name == "analog")
    *direction = Direction148::Analog;
  else
    return false;
  return true;
}
inline const char* conflict_kind_name148(
    ConflictKind148 kind) {
  switch (kind) {
    case ConflictKind148::SameKeySameContext:
      return "SameKeySameContext";
    case ConflictKind148::ModifierShadowed:
      return "ModifierShadowed";
    case ConflictKind148::AxisPositiveNegativeSameKey:
      return "AxisPositiveNegativeSameKey";
    case ConflictKind148::DeadzoneOutOfRange:
      return "DeadzoneOutOfRange";
    case ConflictKind148::SensitivityOutOfRange:
      return "SensitivityOutOfRange";
    case ConflictKind148::UnboundAction:
      return "UnboundAction";
    case ConflictKind148::OrphanBinding:
      return "OrphanBinding";
    case ConflictKind148::DuplicateBinding:
      return "DuplicateBinding";
    case ConflictKind148::DirectionKindMismatch:
      return "DirectionKindMismatch";
    case ConflictKind148::ButtonScaleInvalid:
      return "ButtonScaleInvalid";
    case ConflictKind148::AxisOneSided:
      return "AxisOneSided";
  }
  return "UnknownConflict";
}

inline std::string modifiers_text148(std::uint32_t mask) {
  if (mask == 0) return "none";
  std::string out;
  const auto add = [&](std::uint32_t bit, const char* name) {
    if ((mask & bit) == 0) return;
    if (!out.empty()) out += "+";
    out += name;
  };
  add(kModCtrl148, "Ctrl");
  add(kModShift148, "Shift");
  add(kModAlt148, "Alt");
  add(kModMeta148, "Meta");
  if ((mask & ~kModKnownMask148) != 0) {
    if (!out.empty()) out += "+";
    out += "UnknownBits";
  }
  return out;
}

namespace detail {
inline std::string err148(const char* name,
                          const std::string& detail) {
  std::string out = "Input148";
  out += name;
  if (!detail.empty()) out += ":" + detail;
  return out;
}
inline bool id_ok148(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLen148) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline std::string num148(double value) {
  char buffer[40];
  std::snprintf(buffer, sizeof(buffer), "%.6g", value);
  return buffer;
}
inline std::string num_exact148(double value) {
  char buffer[40];
  std::snprintf(buffer, sizeof(buffer), "%.17g", value);
  return buffer;
}
inline bool contains148(const std::vector<std::string>& ids,
                        const std::string& id) {
  for (const std::string& entry : ids)
    if (entry == id) return true;
  return false;
}
inline std::string join148(
    const std::vector<std::string>& ids) {
  std::string out;
  for (const std::string& id : ids) {
    if (!out.empty()) out += ",";
    out += id;
  }
  return out;
}
}  // namespace detail

// ---- State -----------------------------------------
struct Context148 {
  std::string name;
  int layer = 0;  // 0..31, orders the contexts
  bool operator==(const Context148& other) const {
    return name == other.name && layer == other.layer;
  }
};

struct Action148 {
  std::string id;
  ActionKind148 kind = ActionKind148::Button;
  std::string context;  // must name a context row
  // Axis shaping, stored (and range-diagnosed) for
  // buttons too, like input60. A finite value
  // outside its range is a named conflict row, not
  // structural invalidity; edits refuse to create
  // one.
  double deadzone = 0.1;     // 0 .. kMaxDeadzone148
  double sensitivity = 1.0;  // (0 .. kMaxSensitivity148]
  bool invert = false;
  bool operator==(const Action148& other) const {
    return id == other.id && kind == other.kind &&
           context == other.context &&
           deadzone == other.deadzone &&
           sensitivity == other.sensitivity &&
           invert == other.invert;
  }
};

struct Binding148 {
  std::string id;         // unique binding row id
  std::string action_id;  // may name a removed action
                          // (orphan row, kept and named)
  Device148 device = Device148::Keyboard;
  std::string control;  // e.g. KeyW, Space, MouseX,
                        // GamepadButtonSouth, LeftStickY
  std::uint32_t modifiers = 0;  // kMod*148 mask
  Direction148 direction = Direction148::None;
  double scale = 1.0;  // nonzero, |scale| <= 4
  // Explicit opt-in to sharing this control; a
  // shared group needs the mark on every binding.
  bool allow_shared = false;
  bool operator==(const Binding148& other) const {
    return id == other.id && action_id == other.action_id &&
           device == other.device &&
           control == other.control &&
           modifiers == other.modifiers &&
           direction == other.direction &&
           scale == other.scale &&
           allow_shared == other.allow_shared;
  }
};

struct State148 {
  std::vector<Context148> contexts;
  std::vector<Action148> actions;
  std::vector<Binding148> bindings;
  bool authored_mapping_only = true;
  // UI-only, excluded from serialization.
  std::string last_error;
  std::string last_status;
  std::string query_action = "move_axis";
  float raw_axis = 0.5f;  // shaping preview input
};

inline State148 make_default_state148() {
  State148 state;
  Context148 fallback;
  fallback.name = kDefaultContext148;
  fallback.layer = 0;
  state.contexts.push_back(fallback);
  return state;
}

inline const Context148* find_context148(
    const State148& state, const std::string& name) {
  for (const Context148& context : state.contexts)
    if (context.name == name) return &context;
  return nullptr;
}
inline const Action148* find_action148(
    const State148& state, const std::string& id) {
  for (const Action148& action : state.actions)
    if (action.id == id) return &action;
  return nullptr;
}
inline const Binding148* find_binding148(
    const State148& state, const std::string& id) {
  for (const Binding148& binding : state.bindings)
    if (binding.id == id) return &binding;
  return nullptr;
}
// Context layer of an action, or -1 when the action
// (or its context) is missing: withheld, not guessed.
inline int action_layer148(const State148& state,
                           const std::string& id) {
  const Action148* action = find_action148(state, id);
  if (action == nullptr) return -1;
  const Context148* context =
      find_context148(state, action->context);
  if (context == nullptr) return -1;
  return context->layer;
}
// Context of a binding through its action, or ""
// when the binding is missing or orphaned: withheld,
// never guessed into a context.
inline std::string binding_context148(
    const State148& state, const std::string& id) {
  const Binding148* binding = find_binding148(state, id);
  if (binding == nullptr) return "";
  const Action148* action =
      find_action148(state, binding->action_id);
  if (action == nullptr) return "";
  return action->context;
}

// ---- Structural validation -------------------------
// Structural validity only: conflicts (same-key,
// shadowed, illegal deadzone, unbound, orphan and
// friends) are diagnostics from conflicts148 below
// and do not fail validation, so a conflicted
// authored map can be inspected and healed one
// edit at a time.
inline std::string validate_state148(const State148& state) {
  if (!state.authored_mapping_only)
    return detail::err148("AuthoredMappingOnlyRequired",
                          "state");
  if (state.contexts.empty() ||
      state.contexts.size() > kMaxContexts148)
    return detail::err148(
        "TooManyContexts",
        "contexts=" + std::to_string(state.contexts.size()));
  if (state.actions.size() > kMaxActions148)
    return detail::err148(
        "TooManyActions",
        "actions=" + std::to_string(state.actions.size()));
  if (state.bindings.size() > kMaxBindings148)
    return detail::err148(
        "TooManyBindings",
        "bindings=" + std::to_string(state.bindings.size()));
  for (std::size_t i = 0; i < state.contexts.size(); ++i) {
    const Context148& context = state.contexts[i];
    if (!detail::id_ok148(context.name))
      return detail::err148("ContextNameInvalid",
                            "name=" + context.name);
    if (context.layer < 0 ||
        context.layer > kMaxContextLayer148)
      return detail::err148(
          "ContextLayerOutOfRange",
          "context=" + context.name + " layer=" +
              std::to_string(context.layer));
    for (std::size_t j = i + 1; j < state.contexts.size();
         ++j)
      if (state.contexts[j].name == context.name)
        return detail::err148("DuplicateContext",
                              "name=" + context.name);
  }
  if (find_context148(state, kDefaultContext148) == nullptr)
    return detail::err148("DefaultContextMissing",
                          std::string("name=") +
                              kDefaultContext148);
  for (std::size_t i = 0; i < state.actions.size(); ++i) {
    const Action148& action = state.actions[i];
    if (!detail::id_ok148(action.id))
      return detail::err148("ActionIdInvalid",
                            "id=" + action.id);
    if (action.kind != ActionKind148::Button &&
        action.kind != ActionKind148::Axis)
      return detail::err148("ActionKindUnknown",
                            "action=" + action.id);
    if (find_context148(state, action.context) == nullptr)
      return detail::err148(
          "ContextMissing",
          "action=" + action.id +
              " context=" + action.context);
    if (!std::isfinite(action.deadzone))
      return detail::err148("DeadzoneNotFinite",
                            "action=" + action.id);
    if (!std::isfinite(action.sensitivity))
      return detail::err148("SensitivityNotFinite",
                            "action=" + action.id);
    for (std::size_t j = i + 1; j < state.actions.size();
         ++j)
      if (state.actions[j].id == action.id)
        return detail::err148("DuplicateAction",
                              "id=" + action.id);
  }
  for (std::size_t i = 0; i < state.bindings.size(); ++i) {
    const Binding148& binding = state.bindings[i];
    if (!detail::id_ok148(binding.id))
      return detail::err148("BindingIdInvalid",
                            "id=" + binding.id);
    if (!detail::id_ok148(binding.action_id))
      return detail::err148(
          "BindingActionInvalid",
          "binding=" + binding.id +
              " action=" + binding.action_id);
    if (binding.device != Device148::Keyboard &&
        binding.device != Device148::Mouse &&
        binding.device != Device148::Gamepad)
      return detail::err148("DeviceUnknown",
                            "binding=" + binding.id);
    if (!detail::id_ok148(binding.control))
      return detail::err148(
          "BindingControlInvalid",
          "binding=" + binding.id +
              " control=" + binding.control);
    if ((binding.modifiers & ~kModKnownMask148) != 0)
      return detail::err148(
          "ModifierMaskUnknown",
          "binding=" + binding.id + " modifiers=" +
              std::to_string(binding.modifiers));
    if (binding.direction != Direction148::None &&
        binding.direction != Direction148::Positive &&
        binding.direction != Direction148::Negative &&
        binding.direction != Direction148::Analog)
      return detail::err148("DirectionUnknown",
                            "binding=" + binding.id);
    if (!std::isfinite(binding.scale) ||
        binding.scale == 0.0 ||
        binding.scale < -kMaxBindingScale148 ||
        binding.scale > kMaxBindingScale148)
      return detail::err148(
          "BindingScaleOutOfRange",
          "binding=" + binding.id + " scale=" +
              detail::num148(binding.scale));
    // An action_id naming no action is an orphan
    // row: representable, named in conflicts / rows /
    // summary, not a validation failure.
    std::size_t per_action = 0;
    for (const Binding148& other : state.bindings)
      if (other.action_id == binding.action_id)
        ++per_action;
    if (per_action > kMaxBindingsPerAction148)
      return detail::err148(
          "TooManyBindingsPerAction",
          "action=" + binding.action_id + " count=" +
              std::to_string(per_action));
    for (std::size_t j = i + 1; j < state.bindings.size();
         ++j)
      if (state.bindings[j].id == binding.id)
        return detail::err148("DuplicateBindingId",
                              "id=" + binding.id);
  }
  return "";
}

inline bool deadzone_legal148(double deadzone) {
  return std::isfinite(deadzone) && deadzone >= 0.0 &&
         deadzone <= kMaxDeadzone148;
}
inline bool sensitivity_legal148(double sensitivity) {
  return std::isfinite(sensitivity) && sensitivity > 0.0 &&
         sensitivity <= kMaxSensitivity148;
}

// ---- Conflicts -------------------------------------
struct Conflict148 {
  ConflictKind148 kind = ConflictKind148::UnboundAction;
  std::string code;     // Input148<Kind>
  std::string context;  // empty when withheld (orphan)
  std::string device;   // empty when not control-bound
  std::string control;  // empty when not control-bound
  std::vector<std::string> action_ids;
  std::vector<std::string> binding_ids;
  std::string detail;  // full named line
};

namespace detail {
inline Conflict148 make_conflict148(
    ConflictKind148 kind, const std::string& context,
    const std::string& device, const std::string& control,
    const std::vector<std::string>& action_ids,
    const std::vector<std::string>& binding_ids,
    const std::string& extra) {
  Conflict148 conflict;
  conflict.kind = kind;
  conflict.code = err148(conflict_kind_name148(kind), "");
  conflict.context = context;
  conflict.device = device;
  conflict.control = control;
  conflict.action_ids = action_ids;
  conflict.binding_ids = binding_ids;
  std::string line = conflict.code;
  line += ":context=";
  line += context.empty() ? "withheld" : context;
  if (!device.empty()) line += ":device=" + device;
  if (!control.empty()) line += ":control=" + control;
  if (!action_ids.empty())
    line += ":actions=" + join148(action_ids);
  if (!binding_ids.empty())
    line += ":bindings=" + join148(binding_ids);
  if (!extra.empty()) line += ":" + extra;
  conflict.detail = line;
  return conflict;
}
}  // namespace detail

// Every named conflict in the state, in kind order
// then authored order. Orphan bindings take part in
// no control group (their context is withheld), so
// they are never guessed into a same-key or
// shadowed group.
inline std::vector<Conflict148> conflicts148(
    const State148& state) {
  std::vector<Conflict148> out;
  const auto context_of = [&](const Binding148& binding) {
    const Action148* action =
        find_action148(state, binding.action_id);
    return action == nullptr ? std::string()
                             : action->context;
  };
  // Same key, same context, several actions.
  for (std::size_t i = 0; i < state.bindings.size(); ++i) {
    const Binding148& leader = state.bindings[i];
    const std::string context = context_of(leader);
    if (context.empty()) continue;  // orphan: withheld
    bool seen = false;
    for (std::size_t j = 0; j < i; ++j) {
      const Binding148& earlier = state.bindings[j];
      if (context_of(earlier) == context &&
          earlier.device == leader.device &&
          earlier.control == leader.control &&
          earlier.modifiers == leader.modifiers)
        seen = true;
    }
    if (seen) continue;
    std::vector<std::string> actions;
    std::vector<std::string> bindings;
    bool all_shared = true;
    for (const Binding148& binding : state.bindings) {
      if (context_of(binding) != context ||
          binding.device != leader.device ||
          binding.control != leader.control ||
          binding.modifiers != leader.modifiers)
        continue;
      bindings.push_back(binding.id);
      if (!binding.allow_shared) all_shared = false;
      if (!detail::contains148(actions, binding.action_id))
        actions.push_back(binding.action_id);
    }
    if (actions.size() > 1 && !all_shared)
      out.push_back(detail::make_conflict148(
          ConflictKind148::SameKeySameContext, context,
          device_name148(leader.device), leader.control,
          actions, bindings,
          "modifiers=" + modifiers_text148(leader.modifiers)));
  }
  // Modifier shadowing: a strict-subset mask on the
  // same control in the same context fires whenever
  // the superset chord fires.
  for (std::size_t i = 0; i < state.bindings.size(); ++i)
    for (std::size_t j = 0; j < state.bindings.size(); ++j) {
      if (i == j) continue;
      const Binding148& subset = state.bindings[i];
      const Binding148& chord = state.bindings[j];
      if (subset.action_id == chord.action_id) continue;
      const std::string context = context_of(chord);
      if (context.empty() || context_of(subset) != context)
        continue;
      if (subset.device != chord.device ||
          subset.control != chord.control)
        continue;
      if (subset.modifiers == chord.modifiers) continue;
      if ((subset.modifiers & chord.modifiers) !=
          subset.modifiers)
        continue;  // not a subset: no shadowing
      if (subset.allow_shared && chord.allow_shared)
        continue;
      std::vector<std::string> actions;
      actions.push_back(chord.action_id);
      actions.push_back(subset.action_id);
      std::vector<std::string> bindings;
      bindings.push_back(chord.id);
      bindings.push_back(subset.id);
      out.push_back(detail::make_conflict148(
          ConflictKind148::ModifierShadowed, context,
          device_name148(chord.device), chord.control,
          actions, bindings,
          "chord=" + modifiers_text148(chord.modifiers) +
              " shadowed_by=" +
              modifiers_text148(subset.modifiers)));
    }
  // One axis action taking both ends from one key.
  for (const Action148& action : state.actions) {
    if (action.kind != ActionKind148::Axis) continue;
    for (std::size_t i = 0; i < state.bindings.size(); ++i) {
      const Binding148& leader = state.bindings[i];
      if (leader.action_id != action.id) continue;
      bool seen = false;
      for (std::size_t j = 0; j < i; ++j) {
        const Binding148& earlier = state.bindings[j];
        if (earlier.action_id == action.id &&
            earlier.device == leader.device &&
            earlier.control == leader.control &&
            earlier.modifiers == leader.modifiers)
          seen = true;
      }
      if (seen) continue;
      bool has_positive = false;
      bool has_negative = false;
      std::vector<std::string> bindings;
      for (const Binding148& binding : state.bindings) {
        if (binding.action_id != action.id ||
            binding.device != leader.device ||
            binding.control != leader.control ||
            binding.modifiers != leader.modifiers)
          continue;
        if (binding.direction == Direction148::Positive) {
          has_positive = true;
          bindings.push_back(binding.id);
        }
        if (binding.direction == Direction148::Negative) {
          has_negative = true;
          bindings.push_back(binding.id);
        }
      }
      if (has_positive && has_negative) {
        std::vector<std::string> actions;
        actions.push_back(action.id);
        out.push_back(detail::make_conflict148(
            ConflictKind148::AxisPositiveNegativeSameKey,
            action.context, device_name148(leader.device),
            leader.control, actions, bindings,
            "modifiers=" +
                modifiers_text148(leader.modifiers)));
      }
    }
  }
  // Illegal shaping values, named with the range.
  for (const Action148& action : state.actions) {
    if (!deadzone_legal148(action.deadzone)) {
      std::vector<std::string> actions;
      actions.push_back(action.id);
      out.push_back(detail::make_conflict148(
          ConflictKind148::DeadzoneOutOfRange,
          action.context, "", "", actions,
          std::vector<std::string>(),
          "deadzone=" + detail::num148(action.deadzone) +
              " range=0.." + detail::num148(kMaxDeadzone148)));
    }
    if (!sensitivity_legal148(action.sensitivity)) {
      std::vector<std::string> actions;
      actions.push_back(action.id);
      out.push_back(detail::make_conflict148(
          ConflictKind148::SensitivityOutOfRange,
          action.context, "", "", actions,
          std::vector<std::string>(),
          "sensitivity=" +
              detail::num148(action.sensitivity) +
              " range=(0.." +
              detail::num148(kMaxSensitivity148) + "]"));
    }
  }
  // Unbound actions (orphan bindings bind nothing).
  for (const Action148& action : state.actions) {
    bool bound = false;
    for (const Binding148& binding : state.bindings)
      if (binding.action_id == action.id) bound = true;
    if (!bound) {
      std::vector<std::string> actions;
      actions.push_back(action.id);
      out.push_back(detail::make_conflict148(
          ConflictKind148::UnboundAction, action.context,
          "", "", actions, std::vector<std::string>(), ""));
    }
  }
  // Orphan bindings: context withheld, never guessed.
  for (const Binding148& binding : state.bindings) {
    if (find_action148(state, binding.action_id) != nullptr)
      continue;
    std::vector<std::string> actions;
    actions.push_back(binding.action_id);
    std::vector<std::string> bindings;
    bindings.push_back(binding.id);
    out.push_back(detail::make_conflict148(
        ConflictKind148::OrphanBinding, "",
        device_name148(binding.device), binding.control,
        actions, bindings, "action_missing"));
  }
  // Exact duplicate bindings on one action.
  for (std::size_t i = 0; i < state.bindings.size(); ++i) {
    const Binding148& leader = state.bindings[i];
    bool seen = false;
    for (std::size_t j = 0; j < i; ++j) {
      const Binding148& earlier = state.bindings[j];
      if (earlier.action_id == leader.action_id &&
          earlier.device == leader.device &&
          earlier.control == leader.control &&
          earlier.modifiers == leader.modifiers &&
          earlier.direction == leader.direction)
        seen = true;
    }
    if (seen) continue;
    std::vector<std::string> bindings;
    for (const Binding148& binding : state.bindings)
      if (binding.action_id == leader.action_id &&
          binding.device == leader.device &&
          binding.control == leader.control &&
          binding.modifiers == leader.modifiers &&
          binding.direction == leader.direction)
        bindings.push_back(binding.id);
    if (bindings.size() > 1) {
      std::vector<std::string> actions;
      actions.push_back(leader.action_id);
      out.push_back(detail::make_conflict148(
          ConflictKind148::DuplicateBinding,
          context_of(leader), device_name148(leader.device),
          leader.control, actions, bindings,
          "direction=" +
              std::string(direction_name148(leader.direction))));
    }
  }
  // Direction / kind mismatch and button scale.
  for (const Binding148& binding : state.bindings) {
    const Action148* action =
        find_action148(state, binding.action_id);
    if (action == nullptr) continue;  // orphan named above
    const bool mismatch =
        (action->kind == ActionKind148::Button &&
         binding.direction != Direction148::None) ||
        (action->kind == ActionKind148::Axis &&
         binding.direction == Direction148::None);
    if (mismatch) {
      std::vector<std::string> actions;
      actions.push_back(action->id);
      std::vector<std::string> bindings;
      bindings.push_back(binding.id);
      out.push_back(detail::make_conflict148(
          ConflictKind148::DirectionKindMismatch,
          action->context, device_name148(binding.device),
          binding.control, actions, bindings,
          std::string("kind=") +
              action_kind_name148(action->kind) +
              " direction=" +
              direction_name148(binding.direction)));
    }
    if (action->kind == ActionKind148::Button &&
        binding.scale != 1.0) {
      std::vector<std::string> actions;
      actions.push_back(action->id);
      std::vector<std::string> bindings;
      bindings.push_back(binding.id);
      out.push_back(detail::make_conflict148(
          ConflictKind148::ButtonScaleInvalid,
          action->context, device_name148(binding.device),
          binding.control, actions, bindings,
          "scale=" + detail::num148(binding.scale)));
    }
  }
  // One-sided axis: digital ends on one side only,
  // no analog source to cover the other.
  for (const Action148& action : state.actions) {
    if (action.kind != ActionKind148::Axis) continue;
    bool has_positive = false;
    bool has_negative = false;
    bool has_analog = false;
    std::vector<std::string> bindings;
    for (const Binding148& binding : state.bindings) {
      if (binding.action_id != action.id) continue;
      bindings.push_back(binding.id);
      if (binding.direction == Direction148::Positive)
        has_positive = true;
      if (binding.direction == Direction148::Negative)
        has_negative = true;
      if (binding.direction == Direction148::Analog)
        has_analog = true;
    }
    if (!bindings.empty() && !has_analog &&
        has_positive != has_negative) {
      std::vector<std::string> actions;
      actions.push_back(action.id);
      out.push_back(detail::make_conflict148(
          ConflictKind148::AxisOneSided, action.context, "",
          "", actions, bindings,
          has_positive ? "only_positive" : "only_negative"));
    }
  }
  return out;
}

inline std::size_t conflict_count148(
    const State148& state, ConflictKind148 kind) {
  std::size_t count = 0;
  for (const Conflict148& conflict : conflicts148(state))
    if (conflict.kind == kind) ++count;
  return count;
}

// ---- Rows, summary and queries ---------------------
struct ContextRow148 {
  std::string name;
  int layer = 0;
  bool is_default = false;
  std::size_t action_count = 0;
  std::size_t binding_count = 0;  // orphans excluded
  std::size_t conflict_count = 0;
  std::string status = "ok";
};
struct ActionRow148 {
  std::string id;
  std::string kind;
  std::string context;
  int layer = -1;  // -1 withheld when unknown
  double deadzone = 0.0;
  double sensitivity = 0.0;
  bool invert = false;
  bool bound = false;
  std::size_t binding_count = 0;
  std::size_t keyboard_count = 0;
  std::size_t mouse_count = 0;
  std::size_t gamepad_count = 0;
  std::size_t conflict_count = 0;
  std::string status = "ok";
};
struct BindingRow148 {
  std::string id;
  std::string action_id;
  bool orphan = false;
  std::string context;  // empty withheld when orphan
  int layer = -1;       // -1 withheld when orphan
  std::string device;
  std::string control;
  std::string modifiers;
  std::string direction;
  double scale = 1.0;
  bool allow_shared = false;
  std::size_t conflict_count = 0;
  std::string status = "ok";
};
struct Summary148 {
  std::size_t context_count = 0;
  std::size_t action_count = 0;
  std::size_t button_count = 0;
  std::size_t axis_count = 0;
  std::size_t binding_count = 0;
  std::size_t bound_action_count = 0;
  std::size_t unbound_count = 0;
  std::size_t orphan_count = 0;
  std::size_t conflict_count = 0;
  // Control tuples used in more than one context:
  // shared across contexts, not a conflict.
  std::size_t cross_context_shared_count = 0;
  std::string status = "ok";
};

namespace detail {
inline std::string status_for148(
    const std::vector<Conflict148>& conflicts,
    const std::string& action_id,
    const std::string& binding_id,
    const std::string& context, std::size_t* count) {
  std::string status;
  std::size_t found = 0;
  for (const Conflict148& conflict : conflicts) {
    const bool hit =
        (!action_id.empty() &&
         contains148(conflict.action_ids, action_id)) ||
        (!binding_id.empty() &&
         contains148(conflict.binding_ids, binding_id)) ||
        (!context.empty() && conflict.context == context);
    if (!hit) continue;
    ++found;
    if (!status.empty()) status += ";";
    status += conflict.code;
  }
  if (count != nullptr) *count = found;
  return status.empty() ? "ok" : status;
}
}  // namespace detail

inline std::vector<ContextRow148> context_rows148(
    const State148& state) {
  const std::vector<Conflict148> conflicts =
      conflicts148(state);
  std::vector<ContextRow148> rows;
  for (const Context148& context : state.contexts) {
    ContextRow148 row;
    row.name = context.name;
    row.layer = context.layer;
    row.is_default = context.name == kDefaultContext148;
    for (const Action148& action : state.actions)
      if (action.context == context.name)
        ++row.action_count;
    for (const Binding148& binding : state.bindings)
      if (binding_context148(state, binding.id) ==
          context.name)
        ++row.binding_count;
    row.status = detail::status_for148(
        conflicts, "", "", context.name,
        &row.conflict_count);
    rows.push_back(row);
  }
  std::sort(rows.begin(), rows.end(),
            [](const ContextRow148& a,
               const ContextRow148& b) {
              if (a.layer != b.layer) return a.layer < b.layer;
              return a.name < b.name;
            });
  return rows;
}

inline std::vector<ActionRow148> action_rows148(
    const State148& state) {
  const std::vector<Conflict148> conflicts =
      conflicts148(state);
  std::vector<ActionRow148> rows;
  for (const Action148& action : state.actions) {
    ActionRow148 row;
    row.id = action.id;
    row.kind = action_kind_name148(action.kind);
    row.context = action.context;
    row.layer = action_layer148(state, action.id);
    row.deadzone = action.deadzone;
    row.sensitivity = action.sensitivity;
    row.invert = action.invert;
    for (const Binding148& binding : state.bindings) {
      if (binding.action_id != action.id) continue;
      ++row.binding_count;
      if (binding.device == Device148::Keyboard)
        ++row.keyboard_count;
      if (binding.device == Device148::Mouse)
        ++row.mouse_count;
      if (binding.device == Device148::Gamepad)
        ++row.gamepad_count;
    }
    row.bound = row.binding_count > 0;
    row.status = detail::status_for148(
        conflicts, action.id, "", "", &row.conflict_count);
    rows.push_back(row);
  }
  return rows;
}

inline std::vector<BindingRow148> binding_rows148(
    const State148& state) {
  const std::vector<Conflict148> conflicts =
      conflicts148(state);
  std::vector<BindingRow148> rows;
  for (const Binding148& binding : state.bindings) {
    BindingRow148 row;
    row.id = binding.id;
    row.action_id = binding.action_id;
    row.orphan =
        find_action148(state, binding.action_id) == nullptr;
    row.context = binding_context148(state, binding.id);
    row.layer = row.orphan
                    ? -1
                    : action_layer148(state,
                                      binding.action_id);
    row.device = device_name148(binding.device);
    row.control = binding.control;
    row.modifiers = modifiers_text148(binding.modifiers);
    row.direction = direction_name148(binding.direction);
    row.scale = binding.scale;
    row.allow_shared = binding.allow_shared;
    row.status = detail::status_for148(
        conflicts, "", binding.id, "", &row.conflict_count);
    rows.push_back(row);
  }
  return rows;
}

inline Summary148 summary148(const State148& state) {
  Summary148 summary;
  summary.context_count = state.contexts.size();
  summary.action_count = state.actions.size();
  summary.binding_count = state.bindings.size();
  for (const Action148& action : state.actions) {
    if (action.kind == ActionKind148::Axis)
      ++summary.axis_count;
    else
      ++summary.button_count;
    bool bound = false;
    for (const Binding148& binding : state.bindings)
      if (binding.action_id == action.id) bound = true;
    if (bound)
      ++summary.bound_action_count;
    else
      ++summary.unbound_count;
  }
  for (const Binding148& binding : state.bindings)
    if (find_action148(state, binding.action_id) == nullptr)
      ++summary.orphan_count;
  // Cross-context shared control tuples.
  for (std::size_t i = 0; i < state.bindings.size(); ++i) {
    const Binding148& leader = state.bindings[i];
    const std::string leader_context =
        binding_context148(state, leader.id);
    if (leader_context.empty()) continue;
    bool seen = false;
    for (std::size_t j = 0; j < i; ++j) {
      const Binding148& earlier = state.bindings[j];
      if (earlier.device == leader.device &&
          earlier.control == leader.control &&
          earlier.modifiers == leader.modifiers &&
          !binding_context148(state, earlier.id).empty())
        seen = true;
    }
    if (seen) continue;
    bool cross = false;
    for (const Binding148& binding : state.bindings) {
      const std::string context =
          binding_context148(state, binding.id);
      if (!context.empty() && context != leader_context &&
          binding.device == leader.device &&
          binding.control == leader.control &&
          binding.modifiers == leader.modifiers)
        cross = true;
    }
    if (cross) ++summary.cross_context_shared_count;
  }
  const std::vector<Conflict148> conflicts =
      conflicts148(state);
  summary.conflict_count = conflicts.size();
  if (conflicts.empty()) {
    summary.status = "ok";
  } else {
    std::string status = detail::err148(
        "Conflicts",
        "count=" + std::to_string(conflicts.size()));
    // One named count per kind present, kind order.
    const ConflictKind148 kinds[] = {
        ConflictKind148::SameKeySameContext,
        ConflictKind148::ModifierShadowed,
        ConflictKind148::AxisPositiveNegativeSameKey,
        ConflictKind148::DeadzoneOutOfRange,
        ConflictKind148::SensitivityOutOfRange,
        ConflictKind148::UnboundAction,
        ConflictKind148::OrphanBinding,
        ConflictKind148::DuplicateBinding,
        ConflictKind148::DirectionKindMismatch,
        ConflictKind148::ButtonScaleInvalid,
        ConflictKind148::AxisOneSided};
    for (ConflictKind148 kind : kinds) {
      std::size_t count = 0;
      for (const Conflict148& conflict : conflicts)
        if (conflict.kind == kind) ++count;
      if (count > 0)
        status += ";" +
                  detail::err148(conflict_kind_name148(kind),
                                 "count=" +
                                     std::to_string(count));
    }
    summary.status = status;
  }
  return summary;
}

struct KeyQuery148 {
  bool known = false;
  std::vector<std::string> action_ids;
  std::string status;
};
// Which actions one control drives in one context.
// A missing context withholds by name; orphan
// bindings are excluded (context withheld) and the
// exclusion is disclosed in the status.
inline KeyQuery148 bindings_for_key148(
    const State148& state, const std::string& context,
    Device148 device, const std::string& control,
    std::uint32_t modifiers) {
  KeyQuery148 query;
  if (find_context148(state, context) == nullptr) {
    query.status = detail::err148(
        "ContextMissing",
        "context=" + context + " control=" + control +
            " withheld");
    return query;
  }
  query.known = true;
  for (const Binding148& binding : state.bindings) {
    if (binding.device != device ||
        binding.control != control ||
        binding.modifiers != modifiers)
      continue;
    if (binding_context148(state, binding.id) != context)
      continue;
    if (!detail::contains148(query.action_ids,
                             binding.action_id))
      query.action_ids.push_back(binding.action_id);
  }
  query.status =
      query.action_ids.empty()
          ? "no_binding"
          : "actions=" + detail::join148(query.action_ids);
  query.status += " orphans_excluded";
  return query;
}

struct ShapeQuery148 {
  bool known = false;
  double value = 0.0;  // meaningful only when known
  std::string status;
};
// Shape a raw axis value like input60 apply_axis:
// clamp, deadzone with rescaling, sensitivity,
// inversion, clamp. Missing / button / illegal
// shaping values withhold by name, never a faked
// zero.
inline ShapeQuery148 shape_axis148(const State148& state,
                                   const std::string& id,
                                   double raw) {
  ShapeQuery148 query;
  const Action148* action = find_action148(state, id);
  if (action == nullptr) {
    query.status = detail::err148(
        "ActionMissing", "action=" + id + " withheld");
    return query;
  }
  if (action->kind != ActionKind148::Axis) {
    query.status = detail::err148(
        "ButtonHasNoAxisValue",
        "action=" + id + " withheld");
    return query;
  }
  if (!deadzone_legal148(action->deadzone)) {
    query.status = detail::err148(
        "DeadzoneOutOfRange",
        "action=" + id + " deadzone=" +
            detail::num148(action->deadzone) + " withheld");
    return query;
  }
  if (!sensitivity_legal148(action->sensitivity)) {
    query.status = detail::err148(
        "SensitivityOutOfRange",
        "action=" + id + " sensitivity=" +
            detail::num148(action->sensitivity) +
            " withheld");
    return query;
  }
  if (!std::isfinite(raw)) {
    query.status = detail::err148(
        "RawAxisNotFinite", "action=" + id + " withheld");
    return query;
  }
  double value = raw;
  if (value > 1.0) value = 1.0;
  if (value < -1.0) value = -1.0;
  const double magnitude = std::fabs(value);
  double shaped = 0.0;
  if (magnitude > action->deadzone) {
    const double rescaled =
        (magnitude - action->deadzone) /
        (1.0 - action->deadzone);
    shaped = (value < 0.0 ? -rescaled : rescaled) *
             action->sensitivity;
    if (action->invert) shaped = -shaped;
    if (shaped > 1.0) shaped = 1.0;
    if (shaped < -1.0) shaped = -1.0;
  }
  query.known = true;
  query.value = shaped;
  query.status = "shaped=" + detail::num148(shaped);
  return query;
}

// ---- Serialization ---------------------------------
inline std::string serialize148(const State148& state) {
  std::string out = "weftforge-input148 1\n";
  out += "settings default_context=";
  out += kDefaultContext148;
  out += state.authored_mapping_only
             ? " authored_mapping_only=1\n"
             : " authored_mapping_only=0\n";
  out += "contexts count=" +
         std::to_string(state.contexts.size()) + "\n";
  for (const Context148& context : state.contexts) {
    out += "context name=" + context.name;
    out += " layer=" + std::to_string(context.layer);
    out += "\n";
  }
  out += "actions count=" +
         std::to_string(state.actions.size()) + "\n";
  for (const Action148& action : state.actions) {
    out += "action id=" + action.id;
    out += " kind=";
    out += action_kind_name148(action.kind);
    out += " context=" + action.context;
    out += " deadzone=" +
           detail::num_exact148(action.deadzone);
    out += " sensitivity=" +
           detail::num_exact148(action.sensitivity);
    out += action.invert ? " invert=1\n" : " invert=0\n";
  }
  out += "bindings count=" +
         std::to_string(state.bindings.size()) + "\n";
  for (const Binding148& binding : state.bindings) {
    out += "binding id=" + binding.id;
    out += " action=" + binding.action_id;
    out += " device=";
    out += device_name148(binding.device);
    out += " control=" + binding.control;
    out += " modifiers=" + std::to_string(binding.modifiers);
    out += " direction=";
    out += direction_name148(binding.direction);
    out += " scale=" + detail::num_exact148(binding.scale);
    out += binding.allow_shared ? " shared=1\n"
                                 : " shared=0\n";
  }
  out += "end\n";
  return out;
}

namespace detail {
inline std::vector<std::string> split_lines148(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t begin = 0;
  while (begin < text.size()) {
    const std::size_t nl = text.find('\n', begin);
    if (nl == std::string::npos) {
      lines.push_back(text.substr(begin));
      break;
    }
    lines.push_back(text.substr(begin, nl - begin));
    begin = nl + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields148(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t begin = 0;
  while (begin < line.size()) {
    const std::size_t sp = line.find(' ', begin);
    if (sp == std::string::npos) {
      fields.push_back(line.substr(begin));
      break;
    }
    fields.push_back(line.substr(begin, sp - begin));
    begin = sp + 1;
  }
  return fields;
}
inline bool field148(const std::vector<std::string>& fields,
                     std::size_t at, const char* key,
                     std::string* value) {
  if (at >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[at].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[at].substr(prefix.size());
  return !value->empty();
}
inline bool parse_count148(const std::string& text,
                           std::size_t* value) {
  if (text.empty() || text.size() > 10) return false;
  std::size_t parsed = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    parsed = parsed * 10 + static_cast<std::size_t>(c - '0');
  }
  *value = parsed;
  return true;
}
inline bool parse_signed148(const std::string& text,
                            int* value) {
  if (text.empty() || text.size() > 11) return false;
  std::size_t at = 0;
  bool negative = false;
  if (text[0] == '-') {
    negative = true;
    at = 1;
    if (text.size() == 1) return false;
  }
  long long parsed = 0;
  for (; at < text.size(); ++at) {
    const char c = text[at];
    if (c < '0' || c > '9') return false;
    parsed = parsed * 10 + (c - '0');
    if (parsed > 1000000) return false;
  }
  *value = static_cast<int>(negative ? -parsed : parsed);
  return true;
}
inline bool parse_mask148(const std::string& text,
                          std::uint32_t* value) {
  std::size_t parsed = 0;
  if (!parse_count148(text, &parsed) || parsed > 1000000)
    return false;
  *value = static_cast<std::uint32_t>(parsed);
  return true;
}
inline bool parse_number148(const std::string& text,
                            double* value) {
  if (text.empty()) return false;
  char* end = nullptr;
  const double parsed = std::strtod(text.c_str(), &end);
  if (end == text.c_str() || *end != '\0') return false;
  if (!std::isfinite(parsed)) return false;
  *value = parsed;
  return true;
}
inline bool parse_flag148(const std::string& text,
                          bool* value) {
  if (text == "0") {
    *value = false;
    return true;
  }
  if (text == "1") {
    *value = true;
    return true;
  }
  return false;
}
inline std::string malformed148(const std::string& where) {
  return err148("MalformedText", where);
}
}  // namespace detail

// Strict parser: exact header, exact field order,
// counts must match the lines that follow, numbers
// finite, no trailing lines, authored_mapping_only
// must be 1, and the whole candidate must validate
// structurally (unique ids, default context,
// action contexts present). Conflicts round-trip:
// an orphan binding and an illegal deadzone are
// named diagnostics, not parse failures. Any
// malformation is refused by name and the target
// state is left byte-identical.
inline std::string deserialize148(const std::string& text,
                                  State148* state) {
  if (state == nullptr)
    return detail::err148("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines148(text);
  std::size_t at = 0;
  const auto next_fields = [&]() {
    std::vector<std::string> fields;
    if (at < lines.size())
      fields = detail::split_fields148(lines[at]);
    ++at;
    return fields;
  };
  if (lines.empty() || lines[0] != "weftforge-input148 1")
    return detail::malformed148("header");
  at = 1;
  State148 candidate;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  candidate.query_action = state->query_action;
  candidate.raw_axis = state->raw_axis;
  {
    const std::vector<std::string> fields = next_fields();
    std::string fallback;
    std::string authored;
    if (fields.size() != 3 || fields[0] != "settings" ||
        !detail::field148(fields, 1, "default_context",
                          &fallback) ||
        !detail::field148(fields, 2, "authored_mapping_only",
                          &authored))
      return detail::malformed148("settings_line");
    if (authored != "1")
      return detail::err148("AuthoredMappingOnlyRequired",
                            "settings");
    candidate.authored_mapping_only = true;
    if (fallback != kDefaultContext148)
      return detail::err148("DefaultContextMismatch",
                            "default_context=" + fallback);
  }
  std::size_t context_count = 0;
  {
    const std::vector<std::string> fields = next_fields();
    std::string count;
    if (fields.size() != 2 || fields[0] != "contexts" ||
        !detail::field148(fields, 1, "count", &count) ||
        !detail::parse_count148(count, &context_count))
      return detail::malformed148("contexts_line");
  }
  if (context_count > kMaxContexts148)
    return detail::err148(
        "TooManyContexts",
        "contexts=" + std::to_string(context_count));
  for (std::size_t i = 0; i < context_count; ++i) {
    const std::vector<std::string> fields = next_fields();
    std::string name;
    std::string layer;
    Context148 context;
    if (fields.size() != 3 || fields[0] != "context" ||
        !detail::field148(fields, 1, "name", &name) ||
        !detail::field148(fields, 2, "layer", &layer) ||
        !detail::parse_signed148(layer, &context.layer))
      return detail::malformed148(
          "context_line=" + std::to_string(i));
    context.name = name;
    candidate.contexts.push_back(context);
  }
  std::size_t action_count = 0;
  {
    const std::vector<std::string> fields = next_fields();
    std::string count;
    if (fields.size() != 2 || fields[0] != "actions" ||
        !detail::field148(fields, 1, "count", &count) ||
        !detail::parse_count148(count, &action_count))
      return detail::malformed148("actions_line");
  }
  if (action_count > kMaxActions148)
    return detail::err148(
        "TooManyActions",
        "actions=" + std::to_string(action_count));
  for (std::size_t i = 0; i < action_count; ++i) {
    const std::vector<std::string> fields = next_fields();
    std::string id;
    std::string kind;
    std::string context;
    std::string deadzone;
    std::string sensitivity;
    std::string invert;
    Action148 action;
    if (fields.size() != 7 || fields[0] != "action" ||
        !detail::field148(fields, 1, "id", &id) ||
        !detail::field148(fields, 2, "kind", &kind) ||
        !detail::field148(fields, 3, "context", &context) ||
        !detail::field148(fields, 4, "deadzone",
                          &deadzone) ||
        !detail::field148(fields, 5, "sensitivity",
                          &sensitivity) ||
        !detail::field148(fields, 6, "invert", &invert) ||
        !detail::parse_number148(deadzone,
                                 &action.deadzone) ||
        !detail::parse_number148(sensitivity,
                                 &action.sensitivity) ||
        !detail::parse_flag148(invert, &action.invert))
      return detail::malformed148(
          "action_line=" + std::to_string(i));
    if (!action_kind_from_name148(kind, &action.kind))
      return detail::err148("ActionKindUnknown",
                            "kind=" + kind);
    action.id = id;
    action.context = context;
    candidate.actions.push_back(action);
  }
  std::size_t binding_count = 0;
  {
    const std::vector<std::string> fields = next_fields();
    std::string count;
    if (fields.size() != 2 || fields[0] != "bindings" ||
        !detail::field148(fields, 1, "count", &count) ||
        !detail::parse_count148(count, &binding_count))
      return detail::malformed148("bindings_line");
  }
  if (binding_count > kMaxBindings148)
    return detail::err148(
        "TooManyBindings",
        "bindings=" + std::to_string(binding_count));
  for (std::size_t i = 0; i < binding_count; ++i) {
    const std::vector<std::string> fields = next_fields();
    std::string id;
    std::string action;
    std::string device;
    std::string control;
    std::string modifiers;
    std::string direction;
    std::string scale;
    std::string shared;
    Binding148 binding;
    if (fields.size() != 9 || fields[0] != "binding" ||
        !detail::field148(fields, 1, "id", &id) ||
        !detail::field148(fields, 2, "action", &action) ||
        !detail::field148(fields, 3, "device", &device) ||
        !detail::field148(fields, 4, "control", &control) ||
        !detail::field148(fields, 5, "modifiers",
                          &modifiers) ||
        !detail::field148(fields, 6, "direction",
                          &direction) ||
        !detail::field148(fields, 7, "scale", &scale) ||
        !detail::field148(fields, 8, "shared", &shared) ||
        !detail::parse_mask148(modifiers,
                               &binding.modifiers) ||
        !detail::parse_number148(scale, &binding.scale) ||
        !detail::parse_flag148(shared, &binding.allow_shared))
      return detail::malformed148(
          "binding_line=" + std::to_string(i));
    if (!device_from_name148(device, &binding.device))
      return detail::err148("DeviceUnknown",
                            "device=" + device);
    if (!direction_from_name148(direction,
                                &binding.direction))
      return detail::err148("DirectionUnknown",
                            "direction=" + direction);
    binding.id = id;
    binding.action_id = action;
    binding.control = control;
    candidate.bindings.push_back(binding);
  }
  if (at >= lines.size() || lines[at] != "end")
    return detail::malformed148("end_line");
  ++at;
  if (at != lines.size())
    return detail::malformed148(
        "trailing_lines=" +
        std::to_string(lines.size() - at));
  const std::string valid = validate_state148(candidate);
  if (!valid.empty()) return valid;
  *state = std::move(candidate);
  return "";
}

namespace detail {
// Commit a candidate only when it validates whole;
// on refusal the state is untouched. UI fields
// carry over.
inline std::string commit148(State148* state,
                             State148 candidate) {
  const std::string valid = validate_state148(candidate);
  if (!valid.empty()) return valid;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  candidate.query_action = state->query_action;
  candidate.raw_axis = state->raw_axis;
  *state = std::move(candidate);
  return "";
}
inline Context148* mutable_context148(
    State148* state, const std::string& name) {
  for (Context148& context : state->contexts)
    if (context.name == name) return &context;
  return nullptr;
}
inline Action148* mutable_action148(State148* state,
                                    const std::string& id) {
  for (Action148& action : state->actions)
    if (action.id == id) return &action;
  return nullptr;
}
inline Binding148* mutable_binding148(State148* state,
                                      const std::string& id) {
  for (Binding148& binding : state->bindings)
    if (binding.id == id) return &binding;
  return nullptr;
}
// Blocking conflict kinds: edits never leave the
// edited binding in one of these. Unbound / orphan /
// illegal-shaping / one-sided diagnostics never
// block an unrelated heal.
inline bool blocking_kind148(ConflictKind148 kind) {
  return kind == ConflictKind148::SameKeySameContext ||
         kind == ConflictKind148::ModifierShadowed ||
         kind ==
             ConflictKind148::AxisPositiveNegativeSameKey ||
         kind == ConflictKind148::DuplicateBinding ||
         kind == ConflictKind148::DirectionKindMismatch ||
         kind == ConflictKind148::ButtonScaleInvalid;
}
inline std::string blocking_for_binding148(
    const State148& candidate, const std::string& id) {
  for (const Conflict148& conflict : conflicts148(candidate))
    if (blocking_kind148(conflict.kind) &&
        contains148(conflict.binding_ids, id))
      return conflict.detail;
  return "";
}
inline std::string blocking_for_action148(
    const State148& candidate, const std::string& id) {
  for (const Binding148& binding : candidate.bindings) {
    if (binding.action_id != id) continue;
    const std::string blocking =
        blocking_for_binding148(candidate, binding.id);
    if (!blocking.empty()) return blocking;
  }
  return "";
}
inline std::string commit_binding_edit148(
    State148* state, State148 candidate,
    const std::string& binding_id) {
  const std::string valid = validate_state148(candidate);
  if (!valid.empty()) return valid;
  const std::string blocking =
      blocking_for_binding148(candidate, binding_id);
  if (!blocking.empty()) return blocking;
  return commit148(state, std::move(candidate));
}
}  // namespace detail

// ---- Transactional edits ---------------------------
inline std::string add_context148(State148* state,
                                  const std::string& name,
                                  int layer) {
  if (state == nullptr)
    return detail::err148("NullTarget", "add_context");
  if (!detail::id_ok148(name))
    return detail::err148("ContextNameInvalid",
                          "name=" + name);
  if (layer < 0 || layer > kMaxContextLayer148)
    return detail::err148(
        "ContextLayerOutOfRange",
        "context=" + name +
            " layer=" + std::to_string(layer));
  if (state->contexts.size() >= kMaxContexts148)
    return detail::err148(
        "TooManyContexts",
        "contexts=" + std::to_string(state->contexts.size()));
  if (find_context148(*state, name) != nullptr)
    return detail::err148("DuplicateContext",
                          "name=" + name);
  State148 candidate = *state;
  Context148 context;
  context.name = name;
  context.layer = layer;
  candidate.contexts.push_back(context);
  return detail::commit148(state, std::move(candidate));
}

inline std::string remove_context148(
    State148* state, const std::string& name) {
  if (state == nullptr)
    return detail::err148("NullTarget", "remove_context");
  if (name == kDefaultContext148)
    return detail::err148("DefaultContextRemovalRefused",
                          "name=" + name);
  if (find_context148(*state, name) == nullptr)
    return detail::err148("ContextMissing",
                          "name=" + name);
  std::size_t in_use = 0;
  for (const Action148& action : state->actions)
    if (action.context == name) ++in_use;
  if (in_use > 0)
    return detail::err148(
        "ContextInUse",
        "name=" + name +
            " actions=" + std::to_string(in_use));
  State148 candidate = *state;
  candidate.contexts.erase(
      std::remove_if(candidate.contexts.begin(),
                     candidate.contexts.end(),
                     [&](const Context148& context) {
                       return context.name == name;
                     }),
      candidate.contexts.end());
  return detail::commit148(state, std::move(candidate));
}

// Rename rewrites its actions in the same
// transaction. The default context keeps its name:
// it is the always-present fallback.
inline std::string rename_context148(
    State148* state, const std::string& name,
    const std::string& next_name) {
  if (state == nullptr)
    return detail::err148("NullTarget", "rename_context");
  if (find_context148(*state, name) == nullptr)
    return detail::err148("ContextMissing",
                          "name=" + name);
  if (name == kDefaultContext148 &&
      next_name != kDefaultContext148)
    return detail::err148("DefaultContextRenameRefused",
                          "name=" + name);
  if (!detail::id_ok148(next_name))
    return detail::err148("ContextNameInvalid",
                          "name=" + next_name);
  if (next_name != name &&
      find_context148(*state, next_name) != nullptr)
    return detail::err148("DuplicateContext",
                          "name=" + next_name);
  State148 candidate = *state;
  detail::mutable_context148(&candidate, name)->name =
      next_name;
  for (Action148& action : candidate.actions)
    if (action.context == name) action.context = next_name;
  return detail::commit148(state, std::move(candidate));
}

inline std::string set_context_layer148(
    State148* state, const std::string& name, int layer) {
  if (state == nullptr)
    return detail::err148("NullTarget", "set_context_layer");
  if (find_context148(*state, name) == nullptr)
    return detail::err148("ContextMissing",
                          "name=" + name);
  if (layer < 0 || layer > kMaxContextLayer148)
    return detail::err148(
        "ContextLayerOutOfRange",
        "context=" + name +
            " layer=" + std::to_string(layer));
  State148 candidate = *state;
  detail::mutable_context148(&candidate, name)->layer =
      layer;
  return detail::commit148(state, std::move(candidate));
}

inline std::string add_action148(State148* state,
                                 const std::string& id,
                                 ActionKind148 kind,
                                 const std::string& context,
                                 double deadzone,
                                 double sensitivity,
                                 bool invert) {
  if (state == nullptr)
    return detail::err148("NullTarget", "add_action");
  if (!detail::id_ok148(id))
    return detail::err148("ActionIdInvalid", "id=" + id);
  if (kind != ActionKind148::Button &&
      kind != ActionKind148::Axis)
    return detail::err148("ActionKindUnknown",
                          "action=" + id);
  if (find_context148(*state, context) == nullptr)
    return detail::err148(
        "ContextMissing",
        "action=" + id + " context=" + context);
  // Edits never create an illegal shaping value.
  if (!deadzone_legal148(deadzone))
    return detail::err148(
        "DeadzoneOutOfRange",
        "action=" + id +
            " deadzone=" + detail::num148(deadzone));
  if (!sensitivity_legal148(sensitivity))
    return detail::err148(
        "SensitivityOutOfRange",
        "action=" + id +
            " sensitivity=" + detail::num148(sensitivity));
  if (state->actions.size() >= kMaxActions148)
    return detail::err148(
        "TooManyActions",
        "actions=" + std::to_string(state->actions.size()));
  if (find_action148(*state, id) != nullptr)
    return detail::err148("DuplicateAction", "id=" + id);
  State148 candidate = *state;
  Action148 action;
  action.id = id;
  action.kind = kind;
  action.context = context;
  action.deadzone = deadzone;
  action.sensitivity = sensitivity;
  action.invert = invert;
  candidate.actions.push_back(action);
  // A new action starts unbound: named diagnostic,
  // not a refusal.
  return detail::commit148(state, std::move(candidate));
}

// Removing an action orphans its bindings in the
// same transaction (rows kept and named, context
// withheld, never silently reassigned).
inline std::string remove_action148(State148* state,
                                    const std::string& id) {
  if (state == nullptr)
    return detail::err148("NullTarget", "remove_action");
  if (find_action148(*state, id) == nullptr)
    return detail::err148("ActionMissing", "id=" + id);
  State148 candidate = *state;
  candidate.actions.erase(
      std::remove_if(candidate.actions.begin(),
                     candidate.actions.end(),
                     [&](const Action148& action) {
                       return action.id == id;
                     }),
      candidate.actions.end());
  return detail::commit148(state, std::move(candidate));
}

// Rename rewrites its bindings in the same
// transaction. Renaming onto an orphan binding's
// action id would silently adopt that orphan, so
// it is refused by name.
inline std::string rename_action148(
    State148* state, const std::string& id,
    const std::string& next_id) {
  if (state == nullptr)
    return detail::err148("NullTarget", "rename_action");
  if (find_action148(*state, id) == nullptr)
    return detail::err148("ActionMissing", "id=" + id);
  if (!detail::id_ok148(next_id))
    return detail::err148("ActionIdInvalid",
                          "id=" + next_id);
  if (next_id != id &&
      find_action148(*state, next_id) != nullptr)
    return detail::err148("DuplicateAction",
                          "id=" + next_id);
  if (next_id != id)
    for (const Binding148& binding : state->bindings)
      if (binding.action_id == next_id)
        return detail::err148(
            "OrphanAdoptionRefused",
            "action=" + id + " next=" + next_id +
                " binding=" + binding.id);
  State148 candidate = *state;
  detail::mutable_action148(&candidate, id)->id = next_id;
  for (Binding148& binding : candidate.bindings)
    if (binding.action_id == id) binding.action_id = next_id;
  return detail::commit148(state, std::move(candidate));
}

inline std::string set_action_kind148(State148* state,
                                      const std::string& id,
                                      ActionKind148 kind) {
  if (state == nullptr)
    return detail::err148("NullTarget", "set_action_kind");
  if (find_action148(*state, id) == nullptr)
    return detail::err148("ActionMissing", "id=" + id);
  if (kind != ActionKind148::Button &&
      kind != ActionKind148::Axis)
    return detail::err148("ActionKindUnknown",
                          "action=" + id);
  State148 candidate = *state;
  detail::mutable_action148(&candidate, id)->kind = kind;
  const std::string valid = validate_state148(candidate);
  if (!valid.empty()) return valid;
  const std::string blocking =
      detail::blocking_for_action148(candidate, id);
  if (!blocking.empty()) return blocking;
  return detail::commit148(state, std::move(candidate));
}

inline std::string set_action_context148(
    State148* state, const std::string& id,
    const std::string& context) {
  if (state == nullptr)
    return detail::err148("NullTarget",
                          "set_action_context");
  if (find_action148(*state, id) == nullptr)
    return detail::err148("ActionMissing", "id=" + id);
  if (find_context148(*state, context) == nullptr)
    return detail::err148(
        "ContextMissing",
        "action=" + id + " context=" + context);
  State148 candidate = *state;
  detail::mutable_action148(&candidate, id)->context =
      context;
  const std::string valid = validate_state148(candidate);
  if (!valid.empty()) return valid;
  const std::string blocking =
      detail::blocking_for_action148(candidate, id);
  if (!blocking.empty()) return blocking;
  return detail::commit148(state, std::move(candidate));
}

inline std::string set_deadzone148(State148* state,
                                   const std::string& id,
                                   double deadzone) {
  if (state == nullptr)
    return detail::err148("NullTarget", "set_deadzone");
  if (find_action148(*state, id) == nullptr)
    return detail::err148("ActionMissing", "id=" + id);
  if (!deadzone_legal148(deadzone))
    return detail::err148(
        "DeadzoneOutOfRange",
        "action=" + id +
            " deadzone=" + detail::num148(deadzone) +
            " range=0.." + detail::num148(kMaxDeadzone148));
  State148 candidate = *state;
  detail::mutable_action148(&candidate, id)->deadzone =
      deadzone;
  return detail::commit148(state, std::move(candidate));
}

inline std::string set_sensitivity148(State148* state,
                                      const std::string& id,
                                      double sensitivity) {
  if (state == nullptr)
    return detail::err148("NullTarget", "set_sensitivity");
  if (find_action148(*state, id) == nullptr)
    return detail::err148("ActionMissing", "id=" + id);
  if (!sensitivity_legal148(sensitivity))
    return detail::err148(
        "SensitivityOutOfRange",
        "action=" + id +
            " sensitivity=" + detail::num148(sensitivity) +
            " range=(0.." +
            detail::num148(kMaxSensitivity148) + "]");
  State148 candidate = *state;
  detail::mutable_action148(&candidate, id)->sensitivity =
      sensitivity;
  return detail::commit148(state, std::move(candidate));
}

inline std::string set_invert148(State148* state,
                                 const std::string& id,
                                 bool invert) {
  if (state == nullptr)
    return detail::err148("NullTarget", "set_invert");
  if (find_action148(*state, id) == nullptr)
    return detail::err148("ActionMissing", "id=" + id);
  State148 candidate = *state;
  detail::mutable_action148(&candidate, id)->invert = invert;
  return detail::commit148(state, std::move(candidate));
}

// Edits never create orphans: the named action must
// exist, and the new binding must not land in a
// blocking conflict (refused by that conflict's
// name, byte-identical).
inline std::string add_binding148(State148* state,
                                  const Binding148& binding) {
  if (state == nullptr)
    return detail::err148("NullTarget", "add_binding");
  if (!detail::id_ok148(binding.id))
    return detail::err148("BindingIdInvalid",
                          "id=" + binding.id);
  if (find_binding148(*state, binding.id) != nullptr)
    return detail::err148("DuplicateBindingId",
                          "id=" + binding.id);
  if (find_action148(*state, binding.action_id) == nullptr)
    return detail::err148(
        "BindingActionMissing",
        "binding=" + binding.id +
            " action=" + binding.action_id);
  if (state->bindings.size() >= kMaxBindings148)
    return detail::err148(
        "TooManyBindings",
        "bindings=" + std::to_string(state->bindings.size()));
  State148 candidate = *state;
  candidate.bindings.push_back(binding);
  return detail::commit_binding_edit148(
      state, std::move(candidate), binding.id);
}

inline std::string remove_binding148(State148* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err148("NullTarget", "remove_binding");
  if (find_binding148(*state, id) == nullptr)
    return detail::err148("BindingMissing", "id=" + id);
  State148 candidate = *state;
  candidate.bindings.erase(
      std::remove_if(candidate.bindings.begin(),
                     candidate.bindings.end(),
                     [&](const Binding148& binding) {
                       return binding.id == id;
                     }),
      candidate.bindings.end());
  return detail::commit148(state, std::move(candidate));
}

// Assign a binding to an action: the orphan heal.
// The target action must exist and the assignment
// must not land in a blocking conflict.
inline std::string assign_binding148(
    State148* state, const std::string& id,
    const std::string& action_id) {
  if (state == nullptr)
    return detail::err148("NullTarget", "assign_binding");
  if (find_binding148(*state, id) == nullptr)
    return detail::err148("BindingMissing", "id=" + id);
  if (find_action148(*state, action_id) == nullptr)
    return detail::err148(
        "BindingActionMissing",
        "binding=" + id + " action=" + action_id);
  State148 candidate = *state;
  detail::mutable_binding148(&candidate, id)->action_id =
      action_id;
  return detail::commit_binding_edit148(
      state, std::move(candidate), id);
}

inline std::string rebind_binding148(
    State148* state, const std::string& id, Device148 device,
    const std::string& control) {
  if (state == nullptr)
    return detail::err148("NullTarget", "rebind_binding");
  if (find_binding148(*state, id) == nullptr)
    return detail::err148("BindingMissing", "id=" + id);
  if (!detail::id_ok148(control))
    return detail::err148(
        "BindingControlInvalid",
        "binding=" + id + " control=" + control);
  State148 candidate = *state;
  Binding148* binding =
      detail::mutable_binding148(&candidate, id);
  binding->device = device;
  binding->control = control;
  return detail::commit_binding_edit148(
      state, std::move(candidate), id);
}

inline std::string set_binding_modifiers148(
    State148* state, const std::string& id,
    std::uint32_t modifiers) {
  if (state == nullptr)
    return detail::err148("NullTarget",
                          "set_binding_modifiers");
  if (find_binding148(*state, id) == nullptr)
    return detail::err148("BindingMissing", "id=" + id);
  if ((modifiers & ~kModKnownMask148) != 0)
    return detail::err148(
        "ModifierMaskUnknown",
        "binding=" + id +
            " modifiers=" + std::to_string(modifiers));
  State148 candidate = *state;
  detail::mutable_binding148(&candidate, id)->modifiers =
      modifiers;
  return detail::commit_binding_edit148(
      state, std::move(candidate), id);
}

inline std::string set_binding_direction148(
    State148* state, const std::string& id,
    Direction148 direction) {
  if (state == nullptr)
    return detail::err148("NullTarget",
                          "set_binding_direction");
  if (find_binding148(*state, id) == nullptr)
    return detail::err148("BindingMissing", "id=" + id);
  State148 candidate = *state;
  detail::mutable_binding148(&candidate, id)->direction =
      direction;
  return detail::commit_binding_edit148(
      state, std::move(candidate), id);
}

inline std::string set_binding_scale148(State148* state,
                                        const std::string& id,
                                        double scale) {
  if (state == nullptr)
    return detail::err148("NullTarget", "set_binding_scale");
  if (find_binding148(*state, id) == nullptr)
    return detail::err148("BindingMissing", "id=" + id);
  State148 candidate = *state;
  detail::mutable_binding148(&candidate, id)->scale = scale;
  return detail::commit_binding_edit148(
      state, std::move(candidate), id);
}

// Marking shared can only exempt, so a partial heal
// (one side marked, the other not yet) is allowed;
// unmarking must not create a blocking conflict.
inline std::string set_binding_shared148(
    State148* state, const std::string& id, bool shared) {
  if (state == nullptr)
    return detail::err148("NullTarget", "set_binding_shared");
  if (find_binding148(*state, id) == nullptr)
    return detail::err148("BindingMissing", "id=" + id);
  State148 candidate = *state;
  detail::mutable_binding148(&candidate, id)->allow_shared =
      shared;
  if (shared)
    return detail::commit148(state, std::move(candidate));
  return detail::commit_binding_edit148(
      state, std::move(candidate), id);
}

inline std::string clear148(State148* state) {
  if (state == nullptr)
    return detail::err148("NullTarget", "clear");
  return detail::commit148(state, make_default_state148());
}

// Disclosed authored example: 3 contexts (gameplay
// layer 0 / ui layer 1 / vehicle layer 2), 8
// actions (6 button, 2 axis), 15 bindings across
// keyboard / mouse /
// gamepad, and exactly 6 conflicts, one of each
// headline kind: interact/crouch share KeyE in
// gameplay (SameKeySameContext), crouch Ctrl+KeyF
// is shadowed by interact plain KeyF
// (ModifierShadowed), move_axis takes positive and
// negative from KeyW (AxisPositiveNegativeSameKey)
// with an illegal deadzone 1.2
// (DeadzoneOutOfRange), photo_mode is unbound
// (UnboundAction), and bind_old_jump references the
// removed legacy_jump action (OrphanBinding,
// context withheld). Space driving jump in gameplay
// and confirm in ui is cross-context sharing, not a
// conflict. Nothing is polled or imported.
inline std::string load_demo148(State148* state) {
  if (state == nullptr)
    return detail::err148("NullTarget", "load_demo");
  State148 candidate = make_default_state148();
  const auto add_context = [&](const char* name, int layer) {
    Context148 context;
    context.name = name;
    context.layer = layer;
    candidate.contexts.push_back(context);
  };
  add_context("ui", 1);
  add_context("vehicle", 2);
  const auto add_action = [&](const char* id,
                              ActionKind148 kind,
                              const char* context,
                              double deadzone,
                              double sensitivity,
                              bool invert) {
    Action148 action;
    action.id = id;
    action.kind = kind;
    action.context = context;
    action.deadzone = deadzone;
    action.sensitivity = sensitivity;
    action.invert = invert;
    candidate.actions.push_back(action);
  };
  add_action("jump", ActionKind148::Button, "gameplay",
             0.1, 1.0, false);
  add_action("interact", ActionKind148::Button, "gameplay",
             0.1, 1.0, false);
  add_action("crouch", ActionKind148::Button, "gameplay",
             0.1, 1.0, false);
  add_action("move_axis", ActionKind148::Axis, "gameplay",
             1.2, 1.0, false);
  add_action("look_axis", ActionKind148::Axis, "gameplay",
             0.2, 1.5, true);
  add_action("confirm", ActionKind148::Button, "ui", 0.1,
             1.0, false);
  add_action("horn", ActionKind148::Button, "vehicle", 0.1,
             1.0, false);
  add_action("photo_mode", ActionKind148::Button,
             "gameplay", 0.1, 1.0, false);
  const auto add_binding = [&](const char* id,
                               const char* action_id,
                               Device148 device,
                               const char* control,
                               std::uint32_t modifiers,
                               Direction148 direction,
                               double scale) {
    Binding148 binding;
    binding.id = id;
    binding.action_id = action_id;
    binding.device = device;
    binding.control = control;
    binding.modifiers = modifiers;
    binding.direction = direction;
    binding.scale = scale;
    candidate.bindings.push_back(binding);
  };
  add_binding("bind_jump_space", "jump",
              Device148::Keyboard, "Space", 0,
              Direction148::None, 1.0);
  add_binding("bind_jump_pad", "jump", Device148::Gamepad,
              "GamepadButtonSouth", 0, Direction148::None,
              1.0);
  add_binding("bind_interact_f", "interact",
              Device148::Keyboard, "KeyF", 0,
              Direction148::None, 1.0);
  add_binding("bind_interact_e", "interact",
              Device148::Keyboard, "KeyE", 0,
              Direction148::None, 1.0);
  add_binding("bind_crouch_ctrl_f", "crouch",
              Device148::Keyboard, "KeyF", kModCtrl148,
              Direction148::None, 1.0);
  add_binding("bind_crouch_e", "crouch",
              Device148::Keyboard, "KeyE", 0,
              Direction148::None, 1.0);
  add_binding("bind_move_w_pos", "move_axis",
              Device148::Keyboard, "KeyW", 0,
              Direction148::Positive, 1.0);
  add_binding("bind_move_w_neg", "move_axis",
              Device148::Keyboard, "KeyW", 0,
              Direction148::Negative, -1.0);
  add_binding("bind_move_stick", "move_axis",
              Device148::Gamepad, "LeftStickY", 0,
              Direction148::Analog, 1.0);
  add_binding("bind_look_mouse", "look_axis",
              Device148::Mouse, "MouseX", 0,
              Direction148::Analog, 1.0);
  add_binding("bind_look_stick", "look_axis",
              Device148::Gamepad, "RightStickX", 0,
              Direction148::Analog, 1.0);
  add_binding("bind_confirm_space", "confirm",
              Device148::Keyboard, "Space", 0,
              Direction148::None, 1.0);
  add_binding("bind_horn_h", "horn", Device148::Keyboard,
              "KeyH", 0, Direction148::None, 1.0);
  add_binding("bind_horn_pad", "horn", Device148::Gamepad,
              "GamepadButtonWest", 0, Direction148::None,
              1.0);
  // Orphan row: legacy_jump is not in the action
  // table (as after a remove_action148), kept and
  // named, context withheld.
  add_binding("bind_old_jump", "legacy_jump",
              Device148::Keyboard, "KeyJ", 0,
              Direction148::None, 1.0);
  return detail::commit148(state, std::move(candidate));
}

inline std::string claim_real_device_input148() {
  return detail::err148("RealDeviceInputNotDone",
                        "input148");
}
inline std::string claim_persistence148() {
  return detail::err148("PersistenceNotDone", "input148");
}
inline std::string claim_real_gpu148() {
  return detail::err148("RealGpuNotVerified", "input148");
}

inline std::string describe148(const State148& state) {
  const Summary148 summary = summary148(state);
  std::string out = "input148 contexts=";
  out += std::to_string(summary.context_count);
  out += " actions=" + std::to_string(summary.action_count);
  out += " buttons=" + std::to_string(summary.button_count);
  out += " axes=" + std::to_string(summary.axis_count);
  out += " bindings=" +
         std::to_string(summary.binding_count);
  out += " bound=" +
         std::to_string(summary.bound_action_count);
  out += " unbound=" + std::to_string(summary.unbound_count);
  out += " orphan=" + std::to_string(summary.orphan_count);
  out += " conflicts=" +
         std::to_string(summary.conflict_count);
  out += " cross_context_shared=" +
         std::to_string(summary.cross_context_shared_count);
  out += " authored_mapping_only=true";
  out += " registry=68 i18n=114 cjk_merge=359";
  out += " real_device_input=NOT_DONE";
  out += " persistence=NOT_DONE";
  out += " real_window=NOT_VERIFIED";
  out += " real_click=NOT_VERIFIED";
  out += " gpu=NOT_VERIFIED";
  return out;
}

// ---- Section render --------------------------------
// English copy matching the Input Mapping panel;
// drawn inside draw_input_mapping below the input60
// editor. Controls edit through the transactional
// API above; the canvas draws the context-by-
// control conflict map (bound / conflict / empty,
// orphan row named), the conflict list names every
// diagnostic, and the tables draw context, action
// and binding rows with orphan context withheld.
// Authored data only: no device is polled and
// nothing is persisted (NOT_DONE).

struct Probe148 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t context_count = 0;
  std::size_t action_count = 0;
  std::size_t binding_count = 0;
  std::size_t bound_action_count = 0;
  std::size_t unbound_count = 0;
  std::size_t orphan_count = 0;
  std::size_t conflict_count = 0;
  bool authored_mapping_only = true;
  Summary148 summary;
  std::vector<ContextRow148> context_rows;
  std::vector<ActionRow148> action_rows;
  std::vector<BindingRow148> binding_rows;
  std::vector<Conflict148> conflicts;
};

struct SectionResult148 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t action_rows_shown = 0;
  std::size_t binding_rows_shown = 0;
  std::size_t conflict_rows_shown = 0;
  std::size_t canvas_cells_shown = 0;
};

namespace detail {
inline void apply_edit148(State148* state,
                          const std::string& error,
                          const std::string& status) {
  state->last_error = error;
  if (error.empty()) state->last_status = status;
}
inline void status_text148(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "ok");
  } else {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", status.c_str());
    ImGui::PopStyleColor();
  }
}
inline std::string unique_id148(const State148& state,
                                const char* prefix) {
  for (int n = 1;; ++n) {
    const std::string id =
        std::string(prefix) + "_" + std::to_string(n);
    if (find_context148(state, id) == nullptr &&
        find_action148(state, id) == nullptr &&
        find_binding148(state, id) == nullptr)
      return id;
  }
}
inline std::string short_control148(
    const std::string& control) {
  if (control == "GamepadButtonSouth") return "PadSouth";
  if (control == "GamepadButtonWest") return "PadWest";
  if (control == "GamepadButtonNorth") return "PadNorth";
  if (control == "GamepadButtonEast") return "PadEast";
  if (control == "LeftStickY") return "LStickY";
  if (control == "LeftStickX") return "LStickX";
  if (control == "RightStickY") return "RStickY";
  if (control == "RightStickX") return "RStickX";
  if (control.size() > 10) return control.substr(0, 10);
  return control;
}
}  // namespace detail

inline SectionResult148 render_section148(
    State148* state, Probe148* probe = nullptr) {
  SectionResult148 result;
  Probe148 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe148();
  if (state == nullptr) {
    result.error =
        detail::err148("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title =
      "Input action / axis conflict map (authored only)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Input action / axis conflict map (authored only)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Input Mapping; authored_mapping_only, "
      "real device input NOT_DONE, persistence "
      "NOT_DONE, real window NOT_VERIFIED)");

  // Authored demo / clear and heal helpers through
  // the transactional API; a refusal stands by name
  // below.
  if (ImGui::SmallButton("Load Authored Demo"))
    detail::apply_edit148(
        state, load_demo148(state),
        "loaded authored demo (3 contexts, 8 actions, "
        "15 bindings, 6 named conflicts, nothing polled)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear"))
    detail::apply_edit148(
        state, clear148(state),
        "cleared to the default gameplay context");
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Context")) {
    const std::string name =
        detail::unique_id148(*state, "context");
    const int layer = static_cast<int>(std::min(
        state->contexts.size(),
        static_cast<std::size_t>(kMaxContextLayer148)));
    detail::apply_edit148(state,
                          add_context148(state, name, layer),
                          "added context " + name);
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Button Action")) {
    const std::string id =
        detail::unique_id148(*state, "action");
    detail::apply_edit148(
        state,
        add_action148(state, id, ActionKind148::Button,
                      kDefaultContext148, 0.1, 1.0, false),
        "added unbound button action " + id);
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Axis Action")) {
    const std::string id =
        detail::unique_id148(*state, "axis");
    detail::apply_edit148(
        state,
        add_action148(state, id, ActionKind148::Axis,
                      kDefaultContext148, 0.15, 1.0, false),
        "added unbound axis action " + id);
  }
  if (ImGui::SmallButton("Bind First Unbound")) {
    const Action148* target = nullptr;
    for (const Action148& action : state->actions) {
      bool bound = false;
      for (const Binding148& binding : state->bindings)
        if (binding.action_id == action.id) bound = true;
      if (!bound) {
        target = &action;
        break;
      }
    }
    if (target == nullptr) {
      detail::apply_edit148(
          state,
          detail::err148("NoUnboundAction", "bind_first"),
          "");
    } else {
      Binding148 binding;
      binding.id = detail::unique_id148(*state, "bind");
      binding.action_id = target->id;
      binding.device = Device148::Keyboard;
      for (int n = 1;; ++n) {
        const std::string control =
            "KeyBind" + std::to_string(n);
        bool used = false;
        for (const Binding148& other : state->bindings)
          if (other.control == control) used = true;
        if (!used) {
          binding.control = control;
          break;
        }
      }
      binding.direction =
          target->kind == ActionKind148::Axis
              ? Direction148::Positive
              : Direction148::None;
      detail::apply_edit148(
          state, add_binding148(state, binding),
          "bound " + target->id + " to " + binding.control);
    }
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Remove First Orphan")) {
    const Binding148* orphan = nullptr;
    for (const Binding148& binding : state->bindings)
      if (find_action148(*state, binding.action_id) ==
          nullptr) {
        orphan = &binding;
        break;
      }
    if (orphan == nullptr) {
      detail::apply_edit148(
          state,
          detail::err148("NoOrphanBinding", "remove_first"),
          "");
    } else {
      const std::string id = orphan->id;
      detail::apply_edit148(
          state, remove_binding148(state, id),
          "removed orphan binding " + id);
    }
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Fix First Deadzone")) {
    const Action148* illegal = nullptr;
    for (const Action148& action : state->actions)
      if (!deadzone_legal148(action.deadzone)) {
        illegal = &action;
        break;
      }
    if (illegal == nullptr) {
      detail::apply_edit148(
          state,
          detail::err148("NoIllegalDeadzone", "fix_first"),
          "");
    } else {
      const std::string id = illegal->id;
      detail::apply_edit148(
          state, set_deadzone148(state, id, 0.15),
          "deadzone of " + id + " set to 0.15");
    }
  }

  const std::vector<ContextRow148> context_rows =
      context_rows148(*state);
  const std::vector<ActionRow148> action_rows =
      action_rows148(*state);
  const std::vector<BindingRow148> binding_rows =
      binding_rows148(*state);
  const std::vector<Conflict148> conflicts =
      conflicts148(*state);
  const Summary148 summary = summary148(*state);
  probe->context_rows = context_rows;
  probe->action_rows = action_rows;
  probe->binding_rows = binding_rows;
  probe->conflicts = conflicts;
  probe->summary = summary;
  probe->context_count = summary.context_count;
  probe->action_count = summary.action_count;
  probe->binding_count = summary.binding_count;
  probe->bound_action_count = summary.bound_action_count;
  probe->unbound_count = summary.unbound_count;
  probe->orphan_count = summary.orphan_count;
  probe->conflict_count = summary.conflict_count;
  probe->authored_mapping_only =
      state->authored_mapping_only;

  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu contexts, %zu actions (%zu button, %zu axis, "
      "%zu bound, %zu unbound), %zu bindings (%zu "
      "orphan), %zu conflicts, %zu cross-context "
      "shared controls (not a conflict), summary %s",
      summary.context_count, summary.action_count,
      summary.button_count, summary.axis_count,
      summary.bound_action_count, summary.unbound_count,
      summary.binding_count, summary.orphan_count,
      summary.conflict_count,
      summary.cross_context_shared_count,
      summary.status.c_str());
  ImGui::PopStyleColor();

  // Conflict map canvas: contexts (plus an orphan
  // row while orphans stand) by control. A cell
  // counts the bindings on that control in that
  // context; red cells carry a named conflict.
  std::vector<std::string> controls;
  for (const Binding148& binding : state->bindings)
    if (!detail::contains148(controls, binding.control))
      controls.push_back(binding.control);
  const bool has_orphan = summary.orphan_count > 0;
  const std::size_t canvas_rows =
      context_rows.size() + (has_orphan ? 1 : 0);
  if (!controls.empty() && canvas_rows > 0) {
    const float label_w = 190.0f;
    const float cell_w = std::min(
        84.0f,
        (ImGui::GetContentRegionAvail().x - label_w - 16.0f) /
            static_cast<float>(controls.size()));
    const float cell_h = 34.0f;
    const float canvas_h =
        30.0f + cell_h * static_cast<float>(canvas_rows) +
        8.0f;
    if (ImGui::BeginChild(
            "##input148_canvas", ImVec2(0.0f, canvas_h), true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const ImVec2 grid(origin.x + label_w,
                        origin.y + 26.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "context \\ control");
      for (std::size_t j = 0; j < controls.size(); ++j)
        draw->AddText(
            ImVec2(grid.x + cell_w * static_cast<float>(j) +
                       3.0f,
                   origin.y + 6.0f),
            IM_COL32(215, 218, 226, 255),
            detail::short_control148(controls[j]).c_str());
      for (std::size_t i = 0; i < canvas_rows; ++i) {
        const bool orphan_row =
            has_orphan && i == context_rows.size();
        const std::string row_context =
            orphan_row ? "" : context_rows[i].name;
        const float y =
            grid.y + cell_h * static_cast<float>(i);
        char label[128];
        if (orphan_row)
          std::snprintf(label, sizeof(label),
                        "orphan (withheld)");
        else
          std::snprintf(label, sizeof(label),
                        "%s layer %d%s",
                        context_rows[i].name.c_str(),
                        context_rows[i].layer,
                        context_rows[i].is_default
                            ? " (default)"
                            : "");
        draw->AddText(
            ImVec2(origin.x + 4.0f, y + 9.0f),
            orphan_row ? IM_COL32(255, 150, 110, 255)
                       : IM_COL32(215, 218, 226, 255),
            label);
        for (std::size_t j = 0; j < controls.size(); ++j) {
          std::size_t count = 0;
          for (const Binding148& binding : state->bindings) {
            if (binding.control != controls[j]) continue;
            const std::string context =
                binding_context148(*state, binding.id);
            if (orphan_row ? context.empty()
                           : context == row_context)
              ++count;
          }
          bool conflicted = false;
          for (const Conflict148& conflict : conflicts) {
            if (conflict.control != controls[j]) continue;
            if (orphan_row ? conflict.context.empty()
                           : conflict.context == row_context)
              conflicted = true;
          }
          const ImVec2 cell_min(
              grid.x + cell_w * static_cast<float>(j), y);
          const ImVec2 cell_max(cell_min.x + cell_w - 3.0f,
                                cell_min.y + cell_h - 3.0f);
          ImU32 colour = IM_COL32(42, 45, 56, 255);
          if (count > 0 && orphan_row)
            colour = IM_COL32(230, 150, 80, 255);
          else if (count > 0 && conflicted)
            colour = IM_COL32(215, 80, 70, 255);
          else if (count > 0)
            colour = IM_COL32(90, 200, 110, 255);
          draw->AddRectFilled(cell_min, cell_max, colour);
          draw->AddRect(cell_min, cell_max,
                        IM_COL32(20, 22, 28, 255), 0.0f, 0,
                        1.0f);
          char cell_text[16];
          std::snprintf(cell_text, sizeof(cell_text), "%zu",
                        count);
          draw->AddText(
              ImVec2(cell_min.x + cell_w * 0.5f - 4.0f,
                     cell_min.y + 8.0f),
              count > 0 ? IM_COL32(10, 14, 10, 255)
                        : IM_COL32(120, 126, 140, 255),
              cell_text);
          ++result.canvas_cells_shown;
        }
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Canvas: bindings per context x control; green "
        "bound, red named conflict, orange orphan "
        "(context withheld), dark empty. Same control "
        "in different contexts is not a conflict.");
  } else {
    ImGui::TextDisabled(
        "No bindings yet; load the authored demo above "
        "(none is invented)");
  }

  // Named conflict list, or the ok line.
  if (conflicts.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No conflicts: summary ok");
  } else {
    ImGui::TextUnformatted("Conflicts (named):");
    for (const Conflict148& conflict : conflicts) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", conflict.detail.c_str());
      ImGui::PopStyleColor();
      ++result.conflict_rows_shown;
    }
  }

  // Shaping query: shape_axis148 for one action;
  // illegal deadzone withholds by name.
  {
    const Action148* current =
        find_action148(*state, state->query_action);
    ImGui::SetNextItemWidth(200.0f);
    if (ImGui::BeginCombo(
            "Query action",
            current == nullptr
                ? state->query_action.c_str()
                : current->id.c_str())) {
      for (const ActionRow148& row : action_rows)
        if (ImGui::Selectable(
                row.id.c_str(),
                row.id == state->query_action))
          state->query_action = row.id;
      ImGui::EndCombo();
    }
    ImGui::SameLine();
    ImGui::SetNextItemWidth(180.0f);
    ImGui::SliderFloat("Raw axis", &state->raw_axis, -1.0f,
                       1.0f, "%.2f");
    ImGui::SameLine();
    const ShapeQuery148 shaped = shape_axis148(
        *state, state->query_action,
        static_cast<double>(state->raw_axis));
    if (shaped.known)
      ImGui::TextDisabled("shaped %.3f (%s)", shaped.value,
                          state->query_action.c_str());
    else
      ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f),
                         "shaped withheld: %s",
                         shaped.status.c_str());
  }

  // Context rows.
  if (!context_rows.empty() &&
      ImGui::BeginTable("##input148_contexts", 6,
                        ImGuiTableFlags_Borders |
                            ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn(
        "Context", ImGuiTableColumnFlags_WidthFixed, 180.0f);
    ImGui::TableSetupColumn(
        "Layer", ImGuiTableColumnFlags_WidthFixed, 70.0f);
    ImGui::TableSetupColumn(
        "Actions", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Bindings", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Conflicts", ImGuiTableColumnFlags_WidthFixed,
        90.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const ContextRow148& row : context_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::Text("%s%s", row.name.c_str(),
                  row.is_default ? " (default)" : "");
      ImGui::TableSetColumnIndex(1);
      ImGui::Text("%d", row.layer);
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%zu", row.action_count);
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%zu", row.binding_count);
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%zu", row.conflict_count);
      ImGui::TableSetColumnIndex(5);
      detail::status_text148(row.status);
    }
    ImGui::EndTable();
  }

  // Action rows; unbound and illegal shaping named.
  if (action_rows.empty()) {
    ImGui::TextDisabled(
        "No action rows; load the authored demo above "
        "(none is invented)");
  } else if (ImGui::BeginTable(
                 "##input148_actions", 8,
                 ImGuiTableFlags_Borders |
                     ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn(
        "Action", ImGuiTableColumnFlags_WidthFixed, 140.0f);
    ImGui::TableSetupColumn(
        "Kind", ImGuiTableColumnFlags_WidthFixed, 70.0f);
    ImGui::TableSetupColumn(
        "Context", ImGuiTableColumnFlags_WidthFixed, 130.0f);
    ImGui::TableSetupColumn(
        "Deadzone", ImGuiTableColumnFlags_WidthFixed,
        90.0f);
    ImGui::TableSetupColumn(
        "Sensitivity", ImGuiTableColumnFlags_WidthFixed,
        100.0f);
    ImGui::TableSetupColumn(
        "Invert", ImGuiTableColumnFlags_WidthFixed, 60.0f);
    ImGui::TableSetupColumn(
        "Bindings kb/mouse/pad",
        ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const ActionRow148& row : action_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.kind.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%s layer %d", row.context.c_str(),
                  row.layer);
      ImGui::TableSetColumnIndex(3);
      if (deadzone_legal148(row.deadzone))
        ImGui::Text("%.3g", row.deadzone);
      else
        ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f),
                           "%.3g ILLEGAL", row.deadzone);
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%.3g", row.sensitivity);
      ImGui::TableSetColumnIndex(5);
      ImGui::TextUnformatted(row.invert ? "yes" : "no");
      ImGui::TableSetColumnIndex(6);
      ImGui::Text("%zu (%zu/%zu/%zu)", row.binding_count,
                  row.keyboard_count, row.mouse_count,
                  row.gamepad_count);
      ImGui::TableSetColumnIndex(7);
      detail::status_text148(row.status);
      ++result.action_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Binding rows; orphan context/layer withheld.
  if (binding_rows.empty()) {
    ImGui::TextDisabled("No binding rows");
  } else if (ImGui::BeginTable(
                 "##input148_bindings", 8,
                 ImGuiTableFlags_Borders |
                     ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn(
        "Binding", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Action", ImGuiTableColumnFlags_WidthFixed, 150.0f);
    ImGui::TableSetupColumn(
        "Context", ImGuiTableColumnFlags_WidthFixed, 150.0f);
    ImGui::TableSetupColumn(
        "Device", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Control", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Modifiers", ImGuiTableColumnFlags_WidthFixed,
        100.0f);
    ImGui::TableSetupColumn(
        "Direction/scale",
        ImGuiTableColumnFlags_WidthFixed, 140.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const BindingRow148& row : binding_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.id.c_str());
      ImGui::TableSetColumnIndex(1);
      if (row.orphan)
        ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f),
                           "%s (missing)",
                           row.action_id.c_str());
      else
        ImGui::TextUnformatted(row.action_id.c_str());
      ImGui::TableSetColumnIndex(2);
      if (row.orphan)
        ImGui::TextDisabled("withheld");
      else
        ImGui::Text("%s layer %d", row.context.c_str(),
                    row.layer);
      ImGui::TableSetColumnIndex(3);
      ImGui::TextUnformatted(row.device.c_str());
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%s%s", row.control.c_str(),
                  row.allow_shared ? " shared" : "");
      ImGui::TableSetColumnIndex(5);
      ImGui::TextUnformatted(row.modifiers.c_str());
      ImGui::TableSetColumnIndex(6);
      ImGui::Text("%s %.3g", row.direction.c_str(),
                  row.scale);
      ImGui::TableSetColumnIndex(7);
      detail::status_text148(row.status);
      ++result.binding_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!state->last_error.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.45f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", state->last_error.c_str());
    ImGui::PopStyleColor();
  } else if (!state->last_status.empty()) {
    ImGui::TextDisabled("%s", state->last_status.c_str());
  }
  probe->footer = describe148(*state);
  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::input148
