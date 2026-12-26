#pragma once

// Shuttleforge editor step 16 (sixty-sixth cut,
// 2026-12-26): destruction panel, data layer.
// Fragments form a hierarchy (parent references
// checked, parent cycles refused by name, depth
// and children-per-parent capped; several root
// props may share one panel) and carry volume,
// mass and material, with the implied density
// required to sit inside the material's density
// band; connections join two distinct fragments
// (never an ancestor with its descendant, never a
// duplicate pair) with a break strength and break
// impulse; triggers name one fragment with a
// threshold impulse that must not exceed the
// weakest connection break impulse touching that
// fragment, so the trigger is reachable before the
// fragment tears free. Panel settings cap the
// debris count (the fragment count must fit under
// it, on top of the absolute fragment cap), debris
// lifetime and gravity scale. Every field is
// range-checked and cross-field contradictions are
// refused by name (a glass fragment at steel
// density, an enabled trigger with zero damage
// multiplier, a duplicate trigger threshold on one
// fragment, fragments over the debris cap). Edits
// are transactional: a refused edit leaves the
// panel untouched, and removing a fragment still
// used by a child, a connection or a trigger is
// refused by name. Serialisation is deterministic
// (fixed field order, exact float round-trip) and
// deserialise is strict and transactional.
//
// Caliber, in plain fields: fractured=false
// everywhere. Nothing here fractures geometry,
// spawns debris, runs a destruction simulation or
// writes files; fracture is refused by name.
// Header-only; real-window panel rendering and
// real destruction simulation NOT_VERIFIED.

#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace wf::editor::destruction66 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealDestructionSimulationVerified = false;
inline constexpr std::size_t kMaxFragments = 1024;
inline constexpr std::size_t kMaxConnections = 4096;
inline constexpr std::size_t kMaxTriggers = 1024;
inline constexpr std::size_t kMaxChildrenPerFragment = 64;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr int kMaxFragmentDepth = 16;
inline constexpr float kMaxVolumeM3 = 1000.0f;
inline constexpr float kMaxMassKg = 1000000.0f;
inline constexpr float kMaxStrengthN = 10000000.0f;
inline constexpr float kMaxImpulseNs = 1000000.0f;
inline constexpr float kMaxDamageMultiplier = 10.0f;

enum class Material { Wood, Stone, Metal, Glass, Concrete };

inline const char* material_name(Material material) {
  switch (material) {
    case Material::Wood: return "wood";
    case Material::Stone: return "stone";
    case Material::Metal: return "metal";
    case Material::Glass: return "glass";
    case Material::Concrete: return "concrete";
  }
  return "unknown";
}

// Authoring density bands, kg/m3. A fragment whose
// mass over volume lands outside its material band
// is a material or mass typo, refused by name.
inline void density_band_kg_m3(Material material, float* lo,
                               float* hi) {
  switch (material) {
    case Material::Wood: *lo = 300.0f; *hi = 1200.0f; return;
    case Material::Stone: *lo = 1800.0f; *hi = 3200.0f; return;
    case Material::Metal: *lo = 2000.0f; *hi = 12000.0f; return;
    case Material::Glass: *lo = 2000.0f; *hi = 3000.0f; return;
    case Material::Concrete:
      *lo = 1800.0f;
      *hi = 2800.0f;
      return;
  }
  *lo = 0.0f;
  *hi = 0.0f;
}

struct DestructionSettings {
  // Debris cap: fragment count must fit under it.
  int max_debris_count = 256;
  float debris_lifetime_s = 10.0f;
  float gravity_scale = 1.0f;
  bool chain_reaction = false;
  bool operator==(const DestructionSettings& o) const {
    return max_debris_count == o.max_debris_count &&
           debris_lifetime_s == o.debris_lifetime_s &&
           gravity_scale == o.gravity_scale &&
           chain_reaction == o.chain_reaction;
  }
};

struct Fragment {
  std::string id;
  // Empty for a root prop; several roots may share
  // one panel.
  std::string parent_id;
  Material material = Material::Wood;
  float volume_m3 = 0.1f;
  float mass_kg = 60.0f;
  bool operator==(const Fragment& o) const {
    return id == o.id && parent_id == o.parent_id &&
           material == o.material && volume_m3 == o.volume_m3 &&
           mass_kg == o.mass_kg;
  }
};

struct Connection {
  std::string id;
  std::string a_id;
  std::string b_id;
  float strength_n = 1000.0f;
  float break_impulse_ns = 500.0f;
  bool operator==(const Connection& o) const {
    return id == o.id && a_id == o.a_id && b_id == o.b_id &&
           strength_n == o.strength_n &&
           break_impulse_ns == o.break_impulse_ns;
  }
};

struct Trigger {
  std::string id;
  std::string fragment_id;
  float threshold_impulse_ns = 100.0f;
  float damage_multiplier = 1.0f;
  bool enabled = true;
  bool operator==(const Trigger& o) const {
    return id == o.id && fragment_id == o.fragment_id &&
           threshold_impulse_ns == o.threshold_impulse_ns &&
           damage_multiplier == o.damage_multiplier &&
           enabled == o.enabled;
  }
};

struct DestructionPanel {
  DestructionSettings settings;
  std::vector<Fragment> fragments;
  std::vector<Connection> connections;
  std::vector<Trigger> triggers;
  // Plain caliber: authoring data only, never
  // fractured by this layer.
  bool fractured = false;
  const Fragment* find_fragment(const std::string& id) const {
    for (const Fragment& entry : fragments)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  const Connection* find_connection(
      const std::string& id) const {
    for (const Connection& entry : connections)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  const Trigger* find_trigger(const std::string& id) const {
    for (const Trigger& entry : triggers)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  bool operator==(const DestructionPanel& o) const {
    return settings == o.settings &&
           fragments == o.fragments &&
           connections == o.connections &&
           triggers == o.triggers && fractured == o.fractured;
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
  return id.find("..") == std::string::npos;
}
inline std::string fmt(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%g",
                static_cast<double>(value));
  return buf;
}
inline std::string range_error(const std::string& where,
                               const char* name, float value,
                               float lo, float hi,
                               bool exclusive_lo = false) {
  const bool bad = !std::isfinite(value) ||
                   (exclusive_lo ? value <= lo : value < lo) ||
                   value > hi;
  if (!bad) return std::string();
  return std::string("DestructionFieldOutOfRange:") + where +
         ":" + name + "=" + fmt(value) + ":range=" + fmt(lo) +
         ".." + fmt(hi) +
         (exclusive_lo ? ":exclusive_low=true" : "");
}
}  // namespace detail

inline float fragment_density_kg_m3(const Fragment& fragment) {
  if (!(fragment.volume_m3 > 0.0f) ||
      !std::isfinite(fragment.volume_m3) ||
      !std::isfinite(fragment.mass_kg))
    return 0.0f;
  return fragment.mass_kg / fragment.volume_m3;
}

inline std::string validate_settings(
    const DestructionSettings& settings) {
  const std::string where = "settings";
  if (settings.max_debris_count < 1 ||
      settings.max_debris_count >
          static_cast<int>(kMaxFragments))
    return "DestructionFieldOutOfRange:settings"
           ":max_debris_count=" +
           std::to_string(settings.max_debris_count) +
           ":range=1.." + std::to_string(kMaxFragments);
  std::string err;
  if (!(err = detail::range_error(where, "debris_lifetime_s",
                                  settings.debris_lifetime_s,
                                  0.0f, 300.0f, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "gravity_scale",
                                  settings.gravity_scale, 0.0f,
                                  4.0f))
           .empty())
    return err;
  return "";
}

inline std::string validate_fragment(const Fragment& fragment) {
  if (!detail::valid_id(fragment.id))
    return "DestructionFragmentIdInvalid:id=" + fragment.id;
  const std::string where = "id=" + fragment.id;
  if (!fragment.parent_id.empty() &&
      !detail::valid_id(fragment.parent_id))
    return "DestructionFragmentParentIdInvalid:" + where +
           ":parent_id=" + fragment.parent_id;
  if (fragment.parent_id == fragment.id)
    return "DestructionFragmentParentSelf:" + where +
           ":parent_id=" + fragment.parent_id;
  std::string err;
  if (!(err = detail::range_error(where, "volume_m3",
                                  fragment.volume_m3, 0.0f,
                                  kMaxVolumeM3, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "mass_kg",
                                  fragment.mass_kg, 0.0f,
                                  kMaxMassKg, true))
           .empty())
    return err;
  float lo = 0.0f, hi = 0.0f;
  density_band_kg_m3(fragment.material, &lo, &hi);
  const float density = fragment_density_kg_m3(fragment);
  if (density < lo || density > hi)
    return "DestructionDensityOutsideMaterialBand:" + where +
           ":material=" + material_name(fragment.material) +
           ":density_kg_m3=" + detail::fmt(density) +
           ":band_kg_m3=" + detail::fmt(lo) + ".." +
           detail::fmt(hi);
  return "";
}

// Single-connection fields only; endpoints are
// resolved in validate_panel.
inline std::string validate_connection(
    const Connection& connection) {
  if (!detail::valid_id(connection.id))
    return "DestructionConnectionIdInvalid:id=" + connection.id;
  const std::string where = "connection_id=" + connection.id;
  if (!detail::valid_id(connection.a_id))
    return "DestructionConnectionEndpointIdInvalid:" + where +
           ":a_id=" + connection.a_id;
  if (!detail::valid_id(connection.b_id))
    return "DestructionConnectionEndpointIdInvalid:" + where +
           ":b_id=" + connection.b_id;
  if (connection.a_id == connection.b_id)
    return "DestructionConnectionSelf:" + where +
           ":fragment_id=" + connection.a_id;
  std::string err;
  if (!(err = detail::range_error(where, "strength_n",
                                  connection.strength_n, 0.0f,
                                  kMaxStrengthN, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "break_impulse_ns",
                                  connection.break_impulse_ns,
                                  0.0f, kMaxImpulseNs, true))
           .empty())
    return err;
  return "";
}

// Single-trigger fields only; the fragment and the
// connection threshold rule are checked in
// validate_panel.
inline std::string validate_trigger(const Trigger& trigger) {
  if (!detail::valid_id(trigger.id))
    return "DestructionTriggerIdInvalid:id=" + trigger.id;
  const std::string where = "trigger_id=" + trigger.id;
  if (!detail::valid_id(trigger.fragment_id))
    return "DestructionTriggerFragmentIdInvalid:" + where +
           ":fragment_id=" + trigger.fragment_id;
  std::string err;
  if (!(err = detail::range_error(where, "threshold_impulse_ns",
                                  trigger.threshold_impulse_ns,
                                  0.0f, kMaxImpulseNs, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "damage_multiplier",
                                  trigger.damage_multiplier, 0.0f,
                                  kMaxDamageMultiplier))
           .empty())
    return err;
  if (trigger.enabled && trigger.damage_multiplier == 0.0f)
    return "DestructionTriggerEnabledWithZeroMultiplier:" +
           where + ":enabled=true:damage_multiplier=0";
  return "";
}

// Depth of one fragment (root = 0), or -1 when the
// fragment is unknown, a parent dangles, or parents
// cycle.
inline int fragment_depth(const DestructionPanel& panel,
                          const std::string& id) {
  const Fragment* fragment = panel.find_fragment(id);
  if (fragment == nullptr) return -1;
  int depth = 0;
  while (!fragment->parent_id.empty()) {
    fragment = panel.find_fragment(fragment->parent_id);
    if (fragment == nullptr) return -1;
    ++depth;
    if (depth > static_cast<int>(panel.fragments.size()))
      return -1;
  }
  return depth;
}

// True when descendant sits strictly below ancestor.
inline bool is_descendant(const DestructionPanel& panel,
                          const std::string& ancestor_id,
                          const std::string& descendant_id) {
  const Fragment* fragment = panel.find_fragment(descendant_id);
  if (fragment == nullptr ||
      panel.find_fragment(ancestor_id) == nullptr)
    return false;
  std::size_t steps = 0;
  while (!fragment->parent_id.empty()) {
    if (fragment->parent_id == ancestor_id) return true;
    fragment = panel.find_fragment(fragment->parent_id);
    if (fragment == nullptr) return false;
    if (++steps > panel.fragments.size()) return false;
  }
  return false;
}

// Whole-panel validation: settings and the debris
// cap, every fragment, connection and trigger,
// duplicate ids and pairs, dangling parents and
// endpoints, parent cycles, depth and children
// caps, ancestor connections and the trigger
// threshold rule.
inline std::string validate_panel(
    const DestructionPanel& panel) {
  if (panel.fractured)
    return "DestructionFracturedInDataLayer:fractured=true"
           ":expected=false";
  if (panel.fragments.size() > kMaxFragments)
    return "DestructionFragmentCountInvalid:count=" +
           std::to_string(panel.fragments.size()) + ":max=" +
           std::to_string(kMaxFragments);
  if (panel.connections.size() > kMaxConnections)
    return "DestructionConnectionCountInvalid:count=" +
           std::to_string(panel.connections.size()) + ":max=" +
           std::to_string(kMaxConnections);
  if (panel.triggers.size() > kMaxTriggers)
    return "DestructionTriggerCountInvalid:count=" +
           std::to_string(panel.triggers.size()) + ":max=" +
           std::to_string(kMaxTriggers);
  const std::string settings_err =
      validate_settings(panel.settings);
  if (!settings_err.empty()) return settings_err;
  if (panel.fragments.size() >
      static_cast<std::size_t>(panel.settings.max_debris_count))
    return "DestructionDebrisOverCap:fragments=" +
           std::to_string(panel.fragments.size()) +
           ":max_debris_count=" +
           std::to_string(panel.settings.max_debris_count);
  for (std::size_t i = 0; i < panel.fragments.size(); ++i) {
    const std::string err =
        validate_fragment(panel.fragments[i]);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.fragments.size(); ++j)
      if (panel.fragments[j].id == panel.fragments[i].id)
        return "DestructionFragmentIdDuplicate:id=" +
               panel.fragments[i].id;
  }
  for (const Fragment& fragment : panel.fragments) {
    if (!fragment.parent_id.empty() &&
        panel.find_fragment(fragment.parent_id) == nullptr)
      return "DestructionFragmentParentUnknown:id=" +
             fragment.id + ":parent_id=" + fragment.parent_id;
  }
  for (const Fragment& fragment : panel.fragments) {
    const Fragment* cursor = &fragment;
    std::size_t steps = 0;
    while (!cursor->parent_id.empty()) {
      cursor = panel.find_fragment(cursor->parent_id);
      ++steps;
      if (steps > panel.fragments.size())
        return "DestructionFragmentParentCycle:id=" +
               fragment.id + ":parent_id=" + fragment.parent_id +
               ":fragments=" +
               std::to_string(panel.fragments.size());
    }
    const int depth = fragment_depth(panel, fragment.id);
    if (depth > kMaxFragmentDepth)
      return "DestructionFragmentDepthOverCap:id=" +
             fragment.id + ":depth=" + std::to_string(depth) +
             ":max=" + std::to_string(kMaxFragmentDepth);
    std::size_t children = 0;
    for (const Fragment& other : panel.fragments)
      if (other.parent_id == fragment.id) ++children;
    if (children > kMaxChildrenPerFragment)
      return "DestructionFragmentChildrenOverCap:id=" +
             fragment.id + ":children=" +
             std::to_string(children) + ":max=" +
             std::to_string(kMaxChildrenPerFragment);
  }
  for (std::size_t i = 0; i < panel.connections.size(); ++i) {
    const Connection& connection = panel.connections[i];
    const std::string err = validate_connection(connection);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.connections.size();
         ++j) {
      const Connection& other = panel.connections[j];
      if (other.id == connection.id)
        return "DestructionConnectionIdDuplicate:id=" +
               connection.id;
      const bool same_pair =
          (other.a_id == connection.a_id &&
           other.b_id == connection.b_id) ||
          (other.a_id == connection.b_id &&
           other.b_id == connection.a_id);
      if (same_pair)
        return "DestructionConnectionDuplicatePair"
               ":connection_id=" +
               connection.id + ":other_connection_id=" + other.id +
               ":a_id=" + connection.a_id +
               ":b_id=" + connection.b_id;
    }
    const std::string where = "connection_id=" + connection.id;
    if (panel.find_fragment(connection.a_id) == nullptr)
      return "DestructionConnectionEndpointUnknown:" + where +
             ":a_id=" + connection.a_id;
    if (panel.find_fragment(connection.b_id) == nullptr)
      return "DestructionConnectionEndpointUnknown:" + where +
             ":b_id=" + connection.b_id;
    if (is_descendant(panel, connection.a_id, connection.b_id) ||
        is_descendant(panel, connection.b_id, connection.a_id))
      return "DestructionConnectionAncestorPair:" + where +
             ":a_id=" + connection.a_id +
             ":b_id=" + connection.b_id;
  }
  for (std::size_t i = 0; i < panel.triggers.size(); ++i) {
    const Trigger& trigger = panel.triggers[i];
    const std::string err = validate_trigger(trigger);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.triggers.size(); ++j) {
      if (panel.triggers[j].id == trigger.id)
        return "DestructionTriggerIdDuplicate:id=" + trigger.id;
      if (panel.triggers[j].fragment_id == trigger.fragment_id &&
          panel.triggers[j].threshold_impulse_ns ==
              trigger.threshold_impulse_ns)
        return "DestructionTriggerDuplicateThreshold"
               ":trigger_id=" +
               trigger.id + ":other_trigger_id=" +
               panel.triggers[j].id + ":fragment_id=" +
               trigger.fragment_id + ":threshold_impulse_ns=" +
               detail::fmt(trigger.threshold_impulse_ns);
    }
    const std::string where = "trigger_id=" + trigger.id;
    if (panel.find_fragment(trigger.fragment_id) == nullptr)
      return "DestructionTriggerFragmentUnknown:" + where +
             ":fragment_id=" + trigger.fragment_id;
    // Reachable before the fragment tears free: the
    // threshold must fit under the weakest break
    // impulse among connections touching it.
    bool connected = false;
    float weakest = 0.0f;
    std::string weakest_id;
    for (const Connection& connection : panel.connections) {
      if (connection.a_id != trigger.fragment_id &&
          connection.b_id != trigger.fragment_id)
        continue;
      if (!connected ||
          connection.break_impulse_ns < weakest) {
        connected = true;
        weakest = connection.break_impulse_ns;
        weakest_id = connection.id;
      }
    }
    if (connected && trigger.threshold_impulse_ns > weakest)
      return "DestructionTriggerThresholdOverConnection:" +
             where + ":fragment_id=" + trigger.fragment_id +
             ":threshold_impulse_ns=" +
             detail::fmt(trigger.threshold_impulse_ns) +
             ":weakest_connection_id=" + weakest_id +
             ":break_impulse_ns=" + detail::fmt(weakest);
  }
  return "";
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string set_settings(
    DestructionPanel* panel,
    const DestructionSettings& settings) {
  DestructionPanel next = *panel;
  next.settings = settings;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_fragment(DestructionPanel* panel,
                                const Fragment& fragment) {
  DestructionPanel next = *panel;
  next.fragments.push_back(fragment);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_fragment(DestructionPanel* panel,
                                   const Fragment& fragment) {
  DestructionPanel next = *panel;
  bool found = false;
  for (Fragment& entry : next.fragments)
    if (entry.id == fragment.id) {
      entry = fragment;
      found = true;
    }
  if (!found)
    return "DestructionFragmentUnknown:id=" + fragment.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_fragment(DestructionPanel* panel,
                                   const std::string& id) {
  if (panel->find_fragment(id) == nullptr)
    return "DestructionFragmentUnknown:id=" + id;
  for (const Fragment& fragment : panel->fragments)
    if (fragment.parent_id == id)
      return "DestructionFragmentInUseByChild:id=" + id +
             ":child_id=" + fragment.id;
  for (const Connection& connection : panel->connections)
    if (connection.a_id == id || connection.b_id == id)
      return "DestructionFragmentInUseByConnection:id=" + id +
             ":connection_id=" + connection.id;
  for (const Trigger& trigger : panel->triggers)
    if (trigger.fragment_id == id)
      return "DestructionFragmentInUseByTrigger:id=" + id +
             ":trigger_id=" + trigger.id;
  DestructionPanel next = *panel;
  std::vector<Fragment> kept;
  for (const Fragment& entry : next.fragments)
    if (entry.id != id) kept.push_back(entry);
  next.fragments = kept;
  *panel = next;
  return "";
}
inline std::string add_connection(DestructionPanel* panel,
                                  const Connection& connection) {
  DestructionPanel next = *panel;
  next.connections.push_back(connection);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_connection(
    DestructionPanel* panel, const Connection& connection) {
  DestructionPanel next = *panel;
  bool found = false;
  for (Connection& entry : next.connections)
    if (entry.id == connection.id) {
      entry = connection;
      found = true;
    }
  if (!found)
    return "DestructionConnectionUnknown:id=" + connection.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_connection(DestructionPanel* panel,
                                     const std::string& id) {
  if (panel->find_connection(id) == nullptr)
    return "DestructionConnectionUnknown:id=" + id;
  DestructionPanel next = *panel;
  std::vector<Connection> kept;
  for (const Connection& entry : next.connections)
    if (entry.id != id) kept.push_back(entry);
  next.connections = kept;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_trigger(DestructionPanel* panel,
                               const Trigger& trigger) {
  DestructionPanel next = *panel;
  next.triggers.push_back(trigger);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_trigger(DestructionPanel* panel,
                                  const Trigger& trigger) {
  DestructionPanel next = *panel;
  bool found = false;
  for (Trigger& entry : next.triggers)
    if (entry.id == trigger.id) {
      entry = trigger;
      found = true;
    }
  if (!found) return "DestructionTriggerUnknown:id=" + trigger.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_trigger(DestructionPanel* panel,
                                  const std::string& id) {
  if (panel->find_trigger(id) == nullptr)
    return "DestructionTriggerUnknown:id=" + id;
  DestructionPanel next = *panel;
  std::vector<Trigger> kept;
  for (const Trigger& entry : next.triggers)
    if (entry.id != id) kept.push_back(entry);
  next.triggers = kept;
  *panel = next;
  return "";
}

struct DestructionReport {
  std::string error;
  std::size_t fragment_count = 0;
  std::size_t root_count = 0;
  std::size_t leaf_count = 0;
  int max_depth = 0;
  std::size_t connection_count = 0;
  std::size_t trigger_count = 0;
  double total_mass_kg = 0.0;
  double total_volume_m3 = 0.0;
  // Weakest connection by strength; ties keep the
  // first authored, so the report is deterministic.
  std::string weakest_connection_id;
  float weakest_strength_n = 0.0f;
  int max_debris_count = 0;
  // Report only: nothing is fractured.
  bool fractured = false;
  bool ok() const { return error.empty(); }
};

inline DestructionReport report_destruction(
    const DestructionPanel& panel) {
  DestructionReport report;
  report.error = validate_panel(panel);
  if (!report.error.empty()) return report;
  report.fragment_count = panel.fragments.size();
  report.connection_count = panel.connections.size();
  report.trigger_count = panel.triggers.size();
  report.max_debris_count = panel.settings.max_debris_count;
  for (const Fragment& fragment : panel.fragments) {
    if (fragment.parent_id.empty()) ++report.root_count;
    const int depth = fragment_depth(panel, fragment.id);
    if (depth > report.max_depth) report.max_depth = depth;
    bool has_child = false;
    for (const Fragment& other : panel.fragments)
      if (other.parent_id == fragment.id) has_child = true;
    if (!has_child) ++report.leaf_count;
    report.total_mass_kg +=
        static_cast<double>(fragment.mass_kg);
    report.total_volume_m3 +=
        static_cast<double>(fragment.volume_m3);
  }
  for (const Connection& connection : panel.connections)
    if (report.weakest_connection_id.empty() ||
        connection.strength_n < report.weakest_strength_n) {
      report.weakest_connection_id = connection.id;
      report.weakest_strength_n = connection.strength_n;
    }
  return report;
}

// Fracturing / simulating destruction is outside
// the data layer and is refused by name.
inline std::string fracture(const DestructionPanel& panel) {
  return "DestructionFractureRefused:fractured=" +
         std::string(panel.fractured ? "true" : "false") +
         ":fragments=" + std::to_string(panel.fragments.size()) +
         ":max_debris_count=" +
         std::to_string(panel.settings.max_debris_count) +
         ":real_destruction_simulation=NOT_VERIFIED";
}

inline std::string describe_panel(
    const DestructionPanel& panel) {
  std::size_t roots = 0;
  for (const Fragment& fragment : panel.fragments)
    if (fragment.parent_id.empty()) ++roots;
  return "DestructionPanel fragments=" +
         std::to_string(panel.fragments.size()) +
         " roots=" + std::to_string(roots) +
         " connections=" +
         std::to_string(panel.connections.size()) +
         " triggers=" + std::to_string(panel.triggers.size()) +
         " max_debris_count=" +
         std::to_string(panel.settings.max_debris_count) +
         " fractured=false"
         " real_window=NOT_VERIFIED"
         " real_destruction_simulation=NOT_VERIFIED";
}

// ---- Deterministic serialization -------------------
// Line format, fields in fixed order, strings
// percent-escaped (empty string is "~", a literal
// '~' escapes to %7E), floats with %.9g so a float
// round-trips exactly. Same panel always serializes
// to the same bytes; deserialize is strict about
// structure and transactional on the target panel.

namespace detail {
inline std::string escape(const std::string& value) {
  if (value.empty()) return "~";
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (unsigned char c : value) {
    const bool plain = (c >= 'a' && c <= 'z') ||
                       (c >= 'A' && c <= 'Z') ||
                       (c >= '0' && c <= '9') || c == '_' ||
                       c == '-' || c == '.';
    if (plain) {
      out += static_cast<char>(c);
    } else {
      out += '%';
      out += hex[c >> 4];
      out += hex[c & 0x0f];
    }
  }
  return out;
}
inline bool unescape(const std::string& value,
                     std::string* out) {
  if (value == "~") {
    *out = "";
    return true;
  }
  std::string result;
  for (std::size_t i = 0; i < value.size(); ++i) {
    if (value[i] != '%') {
      result += value[i];
      continue;
    }
    if (i + 2 >= value.size()) return false;
    const auto digit = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      return -1;
    };
    const int hi = digit(value[i + 1]);
    const int lo = digit(value[i + 2]);
    if (hi < 0 || lo < 0) return false;
    result += static_cast<char>(hi * 16 + lo);
    i += 2;
  }
  *out = result;
  return true;
}
inline std::vector<std::string> split_lines(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t start = 0;
  while (start < text.size()) {
    const std::size_t end = text.find('\n', start);
    if (end == std::string::npos) {
      lines.push_back(text.substr(start));
      break;
    }
    lines.push_back(text.substr(start, end - start));
    start = end + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t start = 0;
  while (start <= line.size()) {
    const std::size_t end = line.find(' ', start);
    if (end == std::string::npos) {
      fields.push_back(line.substr(start));
      break;
    }
    fields.push_back(line.substr(start, end - start));
    start = end + 1;
  }
  return fields;
}
inline bool field_value(const std::vector<std::string>& fields,
                        std::size_t index, const char* key,
                        std::string* value) {
  if (index >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[index].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[index].substr(prefix.size());
  return true;
}
inline bool parse_u64(const std::string& text,
                      std::uint64_t* value) {
  if (text.empty() || text.size() > 18) return false;
  std::uint64_t result = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    result = result * 10 + static_cast<std::uint64_t>(c - '0');
  }
  *value = result;
  return true;
}
inline bool parse_i64(const std::string& text,
                      std::int64_t* value) {
  if (text.empty()) return false;
  const bool negative = text[0] == '-';
  std::uint64_t magnitude = 0;
  if (!parse_u64(text.substr(negative ? 1 : 0), &magnitude) ||
      magnitude > 0x7fffffffffffffffull)
    return false;
  *value = negative ? -static_cast<std::int64_t>(magnitude)
                    : static_cast<std::int64_t>(magnitude);
  return true;
}
inline bool parse_f32(const std::string& text, float* value) {
  if (text.empty()) return false;
  errno = 0;
  char* end = nullptr;
  const float parsed = std::strtof(text.c_str(), &end);
  if (errno != 0 || end == text.c_str() ||
      *end != '\0' || !std::isfinite(parsed))
    return false;
  *value = parsed;
  return true;
}
inline std::string fmt_f32(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%.9g",
                static_cast<double>(value == 0.0f ? 0.0f
                                                   : value));
  return buf;
}
inline bool material_from(const std::string& name,
                          Material* material) {
  if (name == "wood") *material = Material::Wood;
  else if (name == "stone") *material = Material::Stone;
  else if (name == "metal") *material = Material::Metal;
  else if (name == "glass") *material = Material::Glass;
  else if (name == "concrete") *material = Material::Concrete;
  else return false;
  return true;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool fractured = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_panel(
    const DestructionPanel& panel) {
  SerializeResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  const DestructionSettings& s = panel.settings;
  std::string& out = result.text;
  out += "destruction66-panel v1\n";
  out += "fractured=false\n";
  out += "settings max_debris_count=" +
         std::to_string(s.max_debris_count) +
         " debris_lifetime_s=" +
         detail::fmt_f32(s.debris_lifetime_s) +
         " gravity_scale=" + detail::fmt_f32(s.gravity_scale) +
         " chain_reaction=" + (s.chain_reaction ? "1" : "0") +
         "\n";
  out += "fragments=" + std::to_string(panel.fragments.size()) +
         "\n";
  for (const Fragment& fragment : panel.fragments)
    out += "fragment id=" + detail::escape(fragment.id) +
           " parent=" + detail::escape(fragment.parent_id) +
           " material=" + material_name(fragment.material) +
           " volume_m3=" + detail::fmt_f32(fragment.volume_m3) +
           " mass_kg=" + detail::fmt_f32(fragment.mass_kg) + "\n";
  out += "connections=" +
         std::to_string(panel.connections.size()) + "\n";
  for (const Connection& connection : panel.connections)
    out += "connection id=" + detail::escape(connection.id) +
           " a=" + detail::escape(connection.a_id) +
           " b=" + detail::escape(connection.b_id) +
           " strength_n=" + detail::fmt_f32(connection.strength_n) +
           " break_impulse_ns=" +
           detail::fmt_f32(connection.break_impulse_ns) + "\n";
  out += "triggers=" + std::to_string(panel.triggers.size()) +
         "\n";
  for (const Trigger& trigger : panel.triggers)
    out += "trigger id=" + detail::escape(trigger.id) +
           " fragment=" + detail::escape(trigger.fragment_id) +
           " threshold_impulse_ns=" +
           detail::fmt_f32(trigger.threshold_impulse_ns) +
           " damage_multiplier=" +
           detail::fmt_f32(trigger.damage_multiplier) +
           " enabled=" + (trigger.enabled ? "1" : "0") + "\n";
  return result;
}

// Strict, transactional parse: on any refusal the
// target panel is left untouched.
inline std::string deserialize_panel(const std::string& text,
                                     DestructionPanel* panel) {
  const std::vector<std::string> lines =
      detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string(
               "DestructionDeserializeInvalid:line=") +
           std::to_string(cursor + 1) + ":reason=" + reason;
  };
  const auto next_fields =
      [&lines, &cursor](const char* tag,
                        std::size_t field_count,
                        std::vector<std::string>* fields) {
        if (cursor >= lines.size()) return false;
        *fields = detail::split_fields(lines[cursor]);
        if (fields->size() != field_count + 1 ||
            (*fields)[0] != tag)
          return false;
        ++cursor;
        return true;
      };
  const auto count_line =
      [&lines, &cursor](const char* key, std::size_t cap,
                        std::uint64_t* count) {
        const std::string prefix = std::string(key) + "=";
        if (cursor >= lines.size() ||
            lines[cursor].compare(0, prefix.size(), prefix) !=
                0 ||
            !detail::parse_u64(
                lines[cursor].substr(prefix.size()), count) ||
            *count > cap)
          return false;
        ++cursor;
        return true;
      };
  if (lines.size() < 2 || lines[0] != "destruction66-panel v1")
    return "DestructionDeserializeInvalid:line=1:reason=header";
  if (lines[1] != "fractured=false")
    return "DestructionDeserializeInvalid:line=2:reason="
           "fractured_not_false";
  cursor = 2;
  DestructionPanel next;
  std::vector<std::string> fields;
  std::string value;
  std::uint64_t count = 0;
  {
    std::int64_t max_debris = 0;
    std::string chain_reaction;
    DestructionSettings& s = next.settings;
    if (!next_fields("settings", 4, &fields) ||
        !detail::field_value(fields, 1, "max_debris_count",
                             &value) ||
        !detail::parse_i64(value, &max_debris) ||
        max_debris < -2147483648ll ||
        max_debris > 2147483647ll ||
        !detail::field_value(fields, 2, "debris_lifetime_s",
                             &value) ||
        !detail::parse_f32(value, &s.debris_lifetime_s) ||
        !detail::field_value(fields, 3, "gravity_scale",
                             &value) ||
        !detail::parse_f32(value, &s.gravity_scale) ||
        !detail::field_value(fields, 4, "chain_reaction",
                             &chain_reaction) ||
        (chain_reaction != "0" && chain_reaction != "1"))
      return fail("settings_line");
    s.max_debris_count = static_cast<int>(max_debris);
    s.chain_reaction = chain_reaction == "1";
  }
  if (!count_line("fragments", kMaxFragments, &count))
    return fail("fragments_count");
  for (std::uint64_t i = 0; i < count; ++i) {
    Fragment fragment;
    if (!next_fields("fragment", 5, &fields) ||
        !detail::field_value(fields, 1, "id", &value) ||
        !detail::unescape(value, &fragment.id) ||
        !detail::field_value(fields, 2, "parent", &value) ||
        !detail::unescape(value, &fragment.parent_id) ||
        !detail::field_value(fields, 3, "material", &value) ||
        !detail::material_from(value, &fragment.material) ||
        !detail::field_value(fields, 4, "volume_m3", &value) ||
        !detail::parse_f32(value, &fragment.volume_m3) ||
        !detail::field_value(fields, 5, "mass_kg", &value) ||
        !detail::parse_f32(value, &fragment.mass_kg))
      return fail("fragment_line");
    next.fragments.push_back(fragment);
  }
  if (!count_line("connections", kMaxConnections, &count))
    return fail("connections_count");
  for (std::uint64_t i = 0; i < count; ++i) {
    Connection connection;
    if (!next_fields("connection", 5, &fields) ||
        !detail::field_value(fields, 1, "id", &value) ||
        !detail::unescape(value, &connection.id) ||
        !detail::field_value(fields, 2, "a", &value) ||
        !detail::unescape(value, &connection.a_id) ||
        !detail::field_value(fields, 3, "b", &value) ||
        !detail::unescape(value, &connection.b_id) ||
        !detail::field_value(fields, 4, "strength_n", &value) ||
        !detail::parse_f32(value, &connection.strength_n) ||
        !detail::field_value(fields, 5, "break_impulse_ns",
                             &value) ||
        !detail::parse_f32(value, &connection.break_impulse_ns))
      return fail("connection_line");
    next.connections.push_back(connection);
  }
  if (!count_line("triggers", kMaxTriggers, &count))
    return fail("triggers_count");
  for (std::uint64_t i = 0; i < count; ++i) {
    Trigger trigger;
    std::string enabled;
    if (!next_fields("trigger", 5, &fields) ||
        !detail::field_value(fields, 1, "id", &value) ||
        !detail::unescape(value, &trigger.id) ||
        !detail::field_value(fields, 2, "fragment", &value) ||
        !detail::unescape(value, &trigger.fragment_id) ||
        !detail::field_value(fields, 3, "threshold_impulse_ns",
                             &value) ||
        !detail::parse_f32(value, &trigger.threshold_impulse_ns) ||
        !detail::field_value(fields, 4, "damage_multiplier",
                             &value) ||
        !detail::parse_f32(value, &trigger.damage_multiplier) ||
        !detail::field_value(fields, 5, "enabled", &enabled) ||
        (enabled != "0" && enabled != "1"))
      return fail("trigger_line");
    trigger.enabled = enabled == "1";
    next.triggers.push_back(trigger);
  }
  if (cursor != lines.size()) return fail("trailing_lines");
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

}  // namespace wf::editor::destruction66
