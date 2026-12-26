#pragma once

// Shuttleforge editor step 21 (seventy-first cut,
// 2026-12-26): mod panel, data layer. Mod manifests
// (id, version, engine range, dependencies with
// version ranges, requested permissions, entry
// point) are validated together: missing or disabled
// required dependencies, version conflicts and
// dependency cycles are refused by name, and the
// load order is a deterministic topological sort
// (lexicographically smallest ready mod first, so
// the same panel always yields the same order).
// Permissions are deny-by-default: a mod only gets
// what an explicit grant allows, grants must match
// a requested permission, and high-risk grants
// (network / process / native code / file write)
// need a written justification. Edits are
// transactional: a refused edit leaves the panel
// untouched. Serialisation is deterministic (fixed
// field order, mods / dependencies / permissions /
// grants sorted) and deserialise is strict and
// transactional.
//
// Caliber, in plain fields: loaded=false
// everywhere. Nothing here loads a mod, runs mod
// code or grants a real capability; load_mods is
// refused by name. Header-only; real-window panel
// rendering and real mod loading NOT_VERIFIED.

#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace wf::editor::mod71 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealModLoadVerified = false;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr std::size_t kMaxMods = 256;
inline constexpr std::size_t kMaxDependencies = 32;

struct SemVer {
  int major = 0;
  int minor = 0;
  int patch = 0;
  std::string prerelease;
  bool operator==(const SemVer& o) const {
    return major == o.major && minor == o.minor &&
           patch == o.patch && prerelease == o.prerelease;
  }
};

inline std::string semver_text(const SemVer& version) {
  std::string out = std::to_string(version.major) + "." +
                    std::to_string(version.minor) + "." +
                    std::to_string(version.patch);
  if (!version.prerelease.empty()) out += "-" + version.prerelease;
  return out;
}

inline int semver_compare(const SemVer& a, const SemVer& b) {
  if (a.major != b.major) return a.major < b.major ? -1 : 1;
  if (a.minor != b.minor) return a.minor < b.minor ? -1 : 1;
  if (a.patch != b.patch) return a.patch < b.patch ? -1 : 1;
  if (a.prerelease == b.prerelease) return 0;
  if (a.prerelease.empty()) return 1;
  if (b.prerelease.empty()) return -1;
  return a.prerelease < b.prerelease ? -1 : 1;
}

namespace detail {
inline bool parse_component(const std::string& text, int* out) {
  if (text.empty() || text.size() > 6) return false;
  if (text.size() > 1 && text[0] == '0') return false;
  int value = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    value = value * 10 + (c - '0');
  }
  *out = value;
  return true;
}
inline bool valid_prerelease(const std::string& text) {
  if (text.empty() || text.size() > 32) return false;
  bool segment_start = true;
  for (char c : text) {
    if (c == '.') {
      if (segment_start) return false;
      segment_start = true;
      continue;
    }
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '-';
    if (!ok) return false;
    segment_start = false;
  }
  return !segment_start;
}
}  // namespace detail

inline bool parse_semver(const std::string& text, SemVer* out) {
  const std::size_t dash = text.find('-');
  const std::string core = text.substr(0, dash);
  const std::string pre = dash == std::string::npos
                              ? ""
                              : text.substr(dash + 1);
  if (dash != std::string::npos && !detail::valid_prerelease(pre))
    return false;
  std::vector<std::string> parts;
  std::size_t start = 0;
  while (start <= core.size()) {
    const std::size_t end = core.find('.', start);
    if (end == std::string::npos) {
      parts.push_back(core.substr(start));
      break;
    }
    parts.push_back(core.substr(start, end - start));
    start = end + 1;
  }
  if (parts.size() != 3) return false;
  SemVer parsed;
  if (!detail::parse_component(parts[0], &parsed.major) ||
      !detail::parse_component(parts[1], &parsed.minor) ||
      !detail::parse_component(parts[2], &parsed.patch))
    return false;
  parsed.prerelease = pre;
  *out = parsed;
  return true;
}

enum class Permission {
  FileRead,
  FileWrite,
  Network,
  Process,
  NativeCode,
  SaveData,
  Input,
  Audio
};
enum class PermissionDecision { Deny, Allow };

inline const char* permission_name(Permission permission) {
  switch (permission) {
    case Permission::FileRead: return "file_read";
    case Permission::FileWrite: return "file_write";
    case Permission::Network: return "network";
    case Permission::Process: return "process";
    case Permission::NativeCode: return "native_code";
    case Permission::SaveData: return "save_data";
    case Permission::Input: return "input";
    case Permission::Audio: return "audio";
  }
  return "unknown";
}
inline const char* decision_name(PermissionDecision decision) {
  return decision == PermissionDecision::Allow ? "allow" : "deny";
}
inline bool permission_high_risk(Permission permission) {
  return permission == Permission::FileWrite ||
         permission == Permission::Network ||
         permission == Permission::Process ||
         permission == Permission::NativeCode;
}

struct ModDependency {
  std::string mod_id;
  SemVer min_version;
  bool has_max = false;
  // Exclusive upper bound when has_max.
  SemVer max_version_exclusive;
  // Optional dependencies may be absent or disabled;
  // when present and enabled the range still binds.
  bool optional = false;
  bool operator==(const ModDependency& o) const {
    return mod_id == o.mod_id && min_version == o.min_version &&
           has_max == o.has_max &&
           max_version_exclusive == o.max_version_exclusive &&
           optional == o.optional;
  }
};

struct ModManifest {
  std::string mod_id;
  std::string display_name;
  SemVer version;
  SemVer engine_min;
  bool has_engine_max = false;
  SemVer engine_max_exclusive;
  // Sorted by mod_id, unique, never self.
  std::vector<ModDependency> dependencies;
  // Sorted by permission enum order, unique.
  std::vector<Permission> requested_permissions;
  // Relative entry path inside the mod package.
  std::string entry_point;
  bool enabled = true;
  bool requests(Permission permission) const {
    for (Permission entry : requested_permissions)
      if (entry == permission) return true;
    return false;
  }
  bool operator==(const ModManifest& o) const {
    return mod_id == o.mod_id && display_name == o.display_name &&
           version == o.version && engine_min == o.engine_min &&
           has_engine_max == o.has_engine_max &&
           engine_max_exclusive == o.engine_max_exclusive &&
           dependencies == o.dependencies &&
           requested_permissions == o.requested_permissions &&
           entry_point == o.entry_point && enabled == o.enabled;
  }
};

struct PermissionGrant {
  std::string mod_id;
  Permission permission = Permission::FileRead;
  PermissionDecision decision = PermissionDecision::Deny;
  // Required in writing for high-risk allows.
  std::string justification;
  bool operator==(const PermissionGrant& o) const {
    return mod_id == o.mod_id && permission == o.permission &&
           decision == o.decision &&
           justification == o.justification;
  }
};

struct ModPanel {
  SemVer engine_version{1, 5, 0, ""};
  // Sorted by mod_id, unique.
  std::vector<ModManifest> mods;
  // Sorted by (mod_id, permission), unique.
  std::vector<PermissionGrant> grants;
  // Deny by default, and that is not negotiable in
  // this layer: anything else is refused by name.
  PermissionDecision default_decision = PermissionDecision::Deny;
  // Plain caliber: authoring data only, never loaded.
  bool loaded = false;
  const ModManifest* find_mod(const std::string& mod_id) const {
    for (const ModManifest& mod : mods)
      if (mod.mod_id == mod_id) return &mod;
    return nullptr;
  }
  bool operator==(const ModPanel& o) const {
    return engine_version == o.engine_version && mods == o.mods &&
           grants == o.grants &&
           default_decision == o.default_decision &&
           loaded == o.loaded;
  }
};

inline ModPanel default_panel() {
  ModPanel panel;
  ModManifest core;
  core.mod_id = "core_lib";
  core.display_name = "Core Library";
  core.version = SemVer{1, 2, 0, ""};
  core.engine_min = SemVer{1, 0, 0, ""};
  core.has_engine_max = true;
  core.engine_max_exclusive = SemVer{2, 0, 0, ""};
  core.requested_permissions = {Permission::SaveData};
  core.entry_point = "scripts/core_lib.aicl";
  panel.mods.push_back(core);
  ModManifest weather;
  weather.mod_id = "weather_pack";
  weather.display_name = "Weather Pack";
  weather.version = SemVer{0, 9, 1, ""};
  weather.engine_min = SemVer{1, 4, 0, ""};
  ModDependency dep;
  dep.mod_id = "core_lib";
  dep.min_version = SemVer{1, 0, 0, ""};
  dep.has_max = true;
  dep.max_version_exclusive = SemVer{2, 0, 0, ""};
  weather.dependencies.push_back(dep);
  weather.requested_permissions = {Permission::FileRead,
                                   Permission::Audio};
  weather.entry_point = "scripts/weather_pack.aicl";
  panel.mods.push_back(weather);
  PermissionGrant grant;
  grant.mod_id = "weather_pack";
  grant.permission = Permission::FileRead;
  grant.decision = PermissionDecision::Allow;
  grant.justification = "read bundled weather assets";
  panel.grants.push_back(grant);
  return panel;
}

namespace detail {
inline bool valid_mod_id(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength) return false;
  if (id[0] < 'a' || id[0] > 'z') return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-';
    if (!ok) return false;
  }
  return true;
}
inline bool valid_display_name(const std::string& name) {
  if (name.empty() || name.size() > 64) return false;
  for (unsigned char c : name)
    if (c < 0x20 || c == 0x7f) return false;
  return name.front() != ' ' && name.back() != ' ';
}
inline bool valid_entry_point(const std::string& path) {
  if (path.empty() || path.size() > 256) return false;
  if (path.front() == '/' || path.back() == '/') return false;
  std::size_t start = 0;
  while (start <= path.size()) {
    const std::size_t end = path.find('/', start);
    const std::string segment =
        path.substr(start, end == std::string::npos
                               ? std::string::npos
                               : end - start);
    if (segment.empty() || segment == "." || segment == "..")
      return false;
    for (char c : segment) {
      const bool ok = (c >= 'a' && c <= 'z') ||
                      (c >= 'A' && c <= 'Z') ||
                      (c >= '0' && c <= '9') || c == '_' ||
                      c == '-' || c == '.';
      if (!ok) return false;
    }
    if (end == std::string::npos) break;
    start = end + 1;
  }
  return path.find('.') != std::string::npos;
}
inline bool has_extension(const std::string& path,
                          const char* extension) {
  const std::string ext = extension;
  return path.size() > ext.size() &&
         path.compare(path.size() - ext.size(), ext.size(), ext) ==
             0;
}
}  // namespace detail

inline std::string validate_version(const std::string& where,
                                    const SemVer& version) {
  if (version.major < 0 || version.minor < 0 || version.patch < 0)
    return "ModVersionNegative:" + where +
           ":version=" + semver_text(version);
  if (!version.prerelease.empty() &&
      !detail::valid_prerelease(version.prerelease))
    return "ModPrereleaseInvalid:" + where +
           ":version=" + semver_text(version);
  return "";
}

inline std::string validate_manifest_shape(
    const ModManifest& mod) {
  if (!detail::valid_mod_id(mod.mod_id))
    return "ModIdInvalid:mod_id=" + mod.mod_id;
  const std::string where = "mod:" + mod.mod_id;
  if (!detail::valid_display_name(mod.display_name))
    return "ModDisplayNameInvalid:" + where;
  std::string err = validate_version(where + ":version",
                                     mod.version);
  if (!err.empty()) return err;
  if (mod.version.major == 0 && mod.version.minor == 0 &&
      mod.version.patch == 0)
    return "ModVersionZero:" + where + ":version=0.0.0";
  err = validate_version(where + ":engine_min", mod.engine_min);
  if (!err.empty()) return err;
  if (mod.has_engine_max) {
    err = validate_version(where + ":engine_max",
                           mod.engine_max_exclusive);
    if (!err.empty()) return err;
    if (semver_compare(mod.engine_max_exclusive,
                       mod.engine_min) <= 0)
      return "ModEngineRangeEmpty:" + where +
             ":engine_min=" + semver_text(mod.engine_min) +
             ":engine_max_exclusive=" +
             semver_text(mod.engine_max_exclusive);
  }
  if (mod.dependencies.size() > kMaxDependencies)
    return "ModDependencyCountOverLimit:" + where +
           ":count=" + std::to_string(mod.dependencies.size());
  for (std::size_t i = 0; i < mod.dependencies.size(); ++i) {
    const ModDependency& dep = mod.dependencies[i];
    if (!detail::valid_mod_id(dep.mod_id))
      return "ModDependencyIdInvalid:" + where +
             ":dependency=" + dep.mod_id;
    if (dep.mod_id == mod.mod_id)
      return "ModDependencySelf:" + where;
    if (i > 0 &&
        mod.dependencies[i - 1].mod_id >= dep.mod_id)
      return "ModDependenciesNotSortedUnique:" + where +
             ":dependency=" + dep.mod_id;
    err = validate_version(where + ":dependency_min",
                           dep.min_version);
    if (!err.empty()) return err;
    if (dep.has_max &&
        semver_compare(dep.max_version_exclusive,
                       dep.min_version) <= 0)
      return "ModDependencyRangeEmpty:" + where +
             ":dependency=" + dep.mod_id +
             ":min=" + semver_text(dep.min_version) +
             ":max_exclusive=" +
             semver_text(dep.max_version_exclusive);
  }
  for (std::size_t i = 1; i < mod.requested_permissions.size();
       ++i)
    if (static_cast<int>(mod.requested_permissions[i - 1]) >=
        static_cast<int>(mod.requested_permissions[i]))
      return "ModPermissionsNotSortedUnique:" + where +
             ":permission=" +
             permission_name(mod.requested_permissions[i]);
  if (!detail::valid_entry_point(mod.entry_point))
    return "ModEntryPointInvalid:" + where +
           ":entry_point=" + mod.entry_point;
  const bool native_entry =
      detail::has_extension(mod.entry_point, ".dll") ||
      detail::has_extension(mod.entry_point, ".so") ||
      detail::has_extension(mod.entry_point, ".dylib");
  const bool script_entry =
      detail::has_extension(mod.entry_point, ".aicl") ||
      detail::has_extension(mod.entry_point, ".lua");
  if (mod.requests(Permission::NativeCode) && !native_entry)
    return "ModNativeEntryNotNative:" + where +
           ":entry_point=" + mod.entry_point;
  if (!mod.requests(Permission::NativeCode) && native_entry)
    return "ModNativeEntryWithoutPermission:" + where +
           ":entry_point=" + mod.entry_point;
  if (!native_entry && !script_entry)
    return "ModEntryPointExtensionUnsupported:" + where +
           ":entry_point=" + mod.entry_point +
           ":supported=.aicl,.lua,.dll,.so,.dylib";
  return "";
}

namespace detail {
// Deterministic cycle hunt over enabled mods:
// visit in mod_id order, follow dependencies in
// authored (sorted) order, report the first cycle
// as a path. Returns "" when acyclic.
inline std::string find_cycle(const ModPanel& panel) {
  std::vector<std::string> state_ids;
  std::vector<int> states;  // 0 unvisited, 1 in stack, 2 done
  for (const ModManifest& mod : panel.mods) {
    state_ids.push_back(mod.mod_id);
    states.push_back(0);
  }
  const auto index_of = [&state_ids](const std::string& id) {
    for (std::size_t i = 0; i < state_ids.size(); ++i)
      if (state_ids[i] == id) return static_cast<int>(i);
    return -1;
  };
  std::vector<std::string> stack;
  std::string cycle;
  // Iterative DFS with an explicit frame stack so a
  // deep graph cannot blow the call stack.
  struct Frame {
    std::size_t mod_index;
    std::size_t dep_index;
  };
  for (std::size_t root = 0; root < panel.mods.size(); ++root) {
    if (!panel.mods[root].enabled || states[root] != 0) continue;
    std::vector<Frame> frames;
    frames.push_back(Frame{root, 0});
    states[root] = 1;
    stack.push_back(panel.mods[root].mod_id);
    while (!frames.empty() && cycle.empty()) {
      Frame& frame = frames.back();
      const ModManifest& mod = panel.mods[frame.mod_index];
      if (frame.dep_index >= mod.dependencies.size()) {
        states[frame.mod_index] = 2;
        stack.pop_back();
        frames.pop_back();
        continue;
      }
      const ModDependency& dep =
          mod.dependencies[frame.dep_index++];
      const int dep_index = index_of(dep.mod_id);
      if (dep_index < 0) continue;
      const ModManifest& target =
          panel.mods[static_cast<std::size_t>(dep_index)];
      if (!target.enabled) continue;
      if (states[static_cast<std::size_t>(dep_index)] == 1) {
        cycle = "ModDependencyCycle:";
        bool in_cycle = false;
        for (const std::string& id : stack) {
          if (id == dep.mod_id) in_cycle = true;
          if (in_cycle) cycle += id + "->";
        }
        cycle += dep.mod_id;
        break;
      }
      if (states[static_cast<std::size_t>(dep_index)] == 0) {
        states[static_cast<std::size_t>(dep_index)] = 1;
        stack.push_back(dep.mod_id);
        frames.push_back(
            Frame{static_cast<std::size_t>(dep_index), 0});
      }
    }
    if (!cycle.empty()) return cycle;
  }
  return "";
}
}  // namespace detail

inline std::string validate_panel(const ModPanel& panel) {
  if (panel.loaded)
    return "ModLoadedInDataLayer:loaded=true:expected=false";
  if (panel.default_decision != PermissionDecision::Deny)
    return "ModPermissionDefaultNotDeny:default=allow"
           ":expected=deny";
  std::string err =
      validate_version("engine_version", panel.engine_version);
  if (!err.empty()) return err;
  if (panel.mods.size() > kMaxMods)
    return "ModCountOverLimit:count=" +
           std::to_string(panel.mods.size()) +
           ":max=" + std::to_string(kMaxMods);
  for (std::size_t i = 0; i < panel.mods.size(); ++i) {
    const ModManifest& mod = panel.mods[i];
    err = validate_manifest_shape(mod);
    if (!err.empty()) return err;
    if (i > 0 && panel.mods[i - 1].mod_id >= mod.mod_id)
      return "ModIdsNotSortedUnique:mod_id=" + mod.mod_id;
    if (mod.enabled &&
        (semver_compare(panel.engine_version, mod.engine_min) <
             0 ||
         (mod.has_engine_max &&
          semver_compare(panel.engine_version,
                         mod.engine_max_exclusive) >= 0)))
      return "ModEngineVersionIncompatible:mod=" + mod.mod_id +
             ":engine=" + semver_text(panel.engine_version) +
             ":engine_min=" + semver_text(mod.engine_min) +
             ":engine_max_exclusive=" +
             (mod.has_engine_max
                  ? semver_text(mod.engine_max_exclusive)
                  : std::string("none"));
  }
  // Dependency resolution for enabled mods. Disabled
  // mods are parked: their own dependencies do not
  // have to resolve until they are enabled again.
  for (const ModManifest& mod : panel.mods) {
    if (!mod.enabled) continue;
    for (const ModDependency& dep : mod.dependencies) {
      const ModManifest* target = panel.find_mod(dep.mod_id);
      if (target == nullptr) {
        if (dep.optional) continue;
        return "ModDependencyMissing:mod=" + mod.mod_id +
               ":dependency=" + dep.mod_id;
      }
      if (!target->enabled) {
        if (dep.optional) continue;
        return "ModDependencyDisabled:mod=" + mod.mod_id +
               ":dependency=" + dep.mod_id;
      }
      if (semver_compare(target->version, dep.min_version) < 0 ||
          (dep.has_max &&
           semver_compare(target->version,
                          dep.max_version_exclusive) >= 0))
        return "ModDependencyVersionConflict:mod=" + mod.mod_id +
               ":dependency=" + dep.mod_id +
               ":found=" + semver_text(target->version) +
               ":min=" + semver_text(dep.min_version) +
               ":max_exclusive=" +
               (dep.has_max ? semver_text(dep.max_version_exclusive)
                            : std::string("none"));
    }
  }
  err = detail::find_cycle(panel);
  if (!err.empty()) return err;
  for (std::size_t i = 0; i < panel.grants.size(); ++i) {
    const PermissionGrant& grant = panel.grants[i];
    if (i > 0) {
      const PermissionGrant& prev = panel.grants[i - 1];
      if (prev.mod_id > grant.mod_id ||
          (prev.mod_id == grant.mod_id &&
           static_cast<int>(prev.permission) >=
               static_cast<int>(grant.permission)))
        return "ModGrantsNotSortedUnique:mod=" + grant.mod_id +
               ":permission=" + permission_name(grant.permission);
    }
    const ModManifest* mod = panel.find_mod(grant.mod_id);
    if (mod == nullptr)
      return "ModGrantUnknownMod:mod=" + grant.mod_id +
             ":permission=" + permission_name(grant.permission);
    if (!mod->requests(grant.permission))
      return "ModPermissionGrantNotRequested:mod=" + grant.mod_id +
             ":permission=" + permission_name(grant.permission);
    if (grant.decision == PermissionDecision::Allow &&
        permission_high_risk(grant.permission) &&
        grant.justification.empty())
      return "ModHighRiskGrantWithoutJustification:mod=" +
             grant.mod_id +
             ":permission=" + permission_name(grant.permission);
    if (grant.justification.size() > 128)
      return "ModGrantJustificationTooLong:mod=" + grant.mod_id +
             ":permission=" + permission_name(grant.permission);
  }
  return "";
}

// Deny by default: only an explicit allow grant for
// a requested permission lets a mod through.
inline PermissionDecision effective_permission(
    const ModPanel& panel, const std::string& mod_id,
    Permission permission) {
  for (const PermissionGrant& grant : panel.grants)
    if (grant.mod_id == mod_id && grant.permission == permission)
      return grant.decision;
  return PermissionDecision::Deny;
}

// Deterministic topological order over enabled mods:
// Kahn's algorithm, always taking the
// lexicographically smallest ready mod_id, so the
// same panel always yields the same order. Empty
// when the panel does not validate.
inline std::vector<std::string> load_order(
    const ModPanel& panel) {
  std::vector<std::string> order;
  if (!validate_panel(panel).empty()) return order;
  std::vector<std::string> done;
  const auto is_done = [&done](const std::string& id) {
    for (const std::string& entry : done)
      if (entry == id) return true;
    return false;
  };
  std::size_t enabled_count = 0;
  for (const ModManifest& mod : panel.mods)
    if (mod.enabled) ++enabled_count;
  while (order.size() < enabled_count) {
    const ModManifest* next = nullptr;
    for (const ModManifest& mod : panel.mods) {
      if (!mod.enabled || is_done(mod.mod_id)) continue;
      bool ready = true;
      for (const ModDependency& dep : mod.dependencies) {
        const ModManifest* target = panel.find_mod(dep.mod_id);
        if (target == nullptr || !target->enabled) continue;
        if (!is_done(dep.mod_id)) ready = false;
      }
      // panel.mods is sorted, so the first ready mod
      // is the lexicographically smallest ready one.
      if (ready) {
        next = &mod;
        break;
      }
    }
    if (next == nullptr) return std::vector<std::string>();
    order.push_back(next->mod_id);
    done.push_back(next->mod_id);
  }
  return order;
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string add_mod(ModPanel* panel,
                           const ModManifest& mod) {
  if (panel->find_mod(mod.mod_id) != nullptr)
    return "ModIdDuplicate:mod_id=" + mod.mod_id;
  ModPanel next = *panel;
  std::size_t at = 0;
  while (at < next.mods.size() && next.mods[at].mod_id < mod.mod_id)
    ++at;
  next.mods.insert(next.mods.begin() +
                       static_cast<std::ptrdiff_t>(at),
                   mod);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_mod(ModPanel* panel,
                              const std::string& mod_id) {
  if (panel->find_mod(mod_id) == nullptr)
    return "ModNotFound:mod_id=" + mod_id;
  ModPanel next = *panel;
  std::vector<ModManifest> kept_mods;
  for (const ModManifest& mod : next.mods)
    if (mod.mod_id != mod_id) kept_mods.push_back(mod);
  next.mods = kept_mods;
  std::vector<PermissionGrant> kept_grants;
  for (const PermissionGrant& grant : next.grants)
    if (grant.mod_id != mod_id) kept_grants.push_back(grant);
  next.grants = kept_grants;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_mod_enabled(ModPanel* panel,
                                   const std::string& mod_id,
                                   bool enabled) {
  if (panel->find_mod(mod_id) == nullptr)
    return "ModNotFound:mod_id=" + mod_id;
  ModPanel next = *panel;
  for (ModManifest& mod : next.mods)
    if (mod.mod_id == mod_id) mod.enabled = enabled;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_permission_grant(
    ModPanel* panel, const PermissionGrant& grant) {
  ModPanel next = *panel;
  bool replaced = false;
  for (PermissionGrant& entry : next.grants)
    if (entry.mod_id == grant.mod_id &&
        entry.permission == grant.permission) {
      entry = grant;
      replaced = true;
    }
  if (!replaced) {
    std::size_t at = 0;
    while (at < next.grants.size() &&
           (next.grants[at].mod_id < grant.mod_id ||
            (next.grants[at].mod_id == grant.mod_id &&
             static_cast<int>(next.grants[at].permission) <
                 static_cast<int>(grant.permission))))
      ++at;
    next.grants.insert(next.grants.begin() +
                           static_cast<std::ptrdiff_t>(at),
                       grant);
  }
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_engine_version(ModPanel* panel,
                                      const SemVer& engine) {
  ModPanel next = *panel;
  next.engine_version = engine;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

struct ModReport {
  std::string error;
  std::size_t mod_count = 0;
  std::size_t enabled_count = 0;
  std::vector<std::string> load_order;
  std::size_t allowed_permission_count = 0;
  // Requested permissions with no allow grant: the
  // deny-by-default remainder, counted plainly.
  std::size_t denied_permission_count = 0;
  // Report only: nothing is loaded.
  bool loaded = false;
  bool ok() const { return error.empty(); }
};

inline ModReport report_mods(const ModPanel& panel) {
  ModReport report;
  report.error = validate_panel(panel);
  if (!report.error.empty()) return report;
  report.mod_count = panel.mods.size();
  for (const ModManifest& mod : panel.mods) {
    if (!mod.enabled) continue;
    ++report.enabled_count;
    for (Permission permission : mod.requested_permissions) {
      if (effective_permission(panel, mod.mod_id, permission) ==
          PermissionDecision::Allow)
        ++report.allowed_permission_count;
      else
        ++report.denied_permission_count;
    }
  }
  report.load_order = load_order(panel);
  return report;
}

// Loading mods is outside the data layer and is
// refused by name, valid order or not.
inline std::string load_mods(const ModPanel& panel) {
  const std::string err = validate_panel(panel);
  if (!err.empty()) return err;
  std::string order;
  for (const std::string& id : load_order(panel)) {
    if (!order.empty()) order += ",";
    order += id;
  }
  return "ModLoadRefused:order=" + order +
         ":loaded=false:real_mod_load=NOT_VERIFIED";
}

inline std::string describe_panel(const ModPanel& panel) {
  const ModReport report = report_mods(panel);
  std::string order;
  for (const std::string& id : report.load_order) {
    if (!order.empty()) order += ",";
    order += id;
  }
  return "ModPanel engine=" + semver_text(panel.engine_version) +
         " mods=" + std::to_string(report.mod_count) +
         " enabled=" + std::to_string(report.enabled_count) +
         " order=" + order +
         " allowed=" +
         std::to_string(report.allowed_permission_count) +
         " denied=" +
         std::to_string(report.denied_permission_count) +
         " default=deny loaded=false"
         " real_window=NOT_VERIFIED"
         " real_mod_load=NOT_VERIFIED";
}

// ---- Deterministic serialization -------------------
// Line format, fields in fixed order. Same panel
// always serializes to the same bytes; deserialize
// is strict about structure and transactional on
// the target panel.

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
inline bool unescape(const std::string& value, std::string* out) {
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
inline bool parse_bool(const std::string& text, bool* value) {
  if (text == "0") { *value = false; return true; }
  if (text == "1") { *value = true; return true; }
  return false;
}
inline const char* bool_text(bool value) {
  return value ? "1" : "0";
}
inline bool permission_from(const std::string& name,
                            Permission* out) {
  if (name == "file_read") *out = Permission::FileRead;
  else if (name == "file_write") *out = Permission::FileWrite;
  else if (name == "network") *out = Permission::Network;
  else if (name == "process") *out = Permission::Process;
  else if (name == "native_code") *out = Permission::NativeCode;
  else if (name == "save_data") *out = Permission::SaveData;
  else if (name == "input") *out = Permission::Input;
  else if (name == "audio") *out = Permission::Audio;
  else return false;
  return true;
}
inline bool decision_from(const std::string& name,
                          PermissionDecision* out) {
  if (name == "deny") *out = PermissionDecision::Deny;
  else if (name == "allow") *out = PermissionDecision::Allow;
  else return false;
  return true;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool loaded = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_panel(const ModPanel& panel) {
  SerializeResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  std::string& out = result.text;
  out += "mod71-panel v1\n";
  out += "loaded=false\n";
  out += "engine version=" + semver_text(panel.engine_version) +
         " default_decision=" +
         decision_name(panel.default_decision) + "\n";
  out += "mods count=" + std::to_string(panel.mods.size()) + "\n";
  for (const ModManifest& mod : panel.mods) {
    out += "mod mod_id=" + detail::escape(mod.mod_id) +
           " display_name=" + detail::escape(mod.display_name) +
           " version=" + semver_text(mod.version) +
           " engine_min=" + semver_text(mod.engine_min) +
           " has_engine_max=" +
           std::string(detail::bool_text(mod.has_engine_max)) +
           " engine_max_exclusive=" +
           semver_text(mod.engine_max_exclusive) +
           " entry_point=" + detail::escape(mod.entry_point) +
           " enabled=" + detail::bool_text(mod.enabled) +
           " dependencies=" +
           std::to_string(mod.dependencies.size()) +
           " permissions=" +
           std::to_string(mod.requested_permissions.size()) + "\n";
    for (const ModDependency& dep : mod.dependencies)
      out += "dependency mod_id=" + detail::escape(dep.mod_id) +
             " min=" + semver_text(dep.min_version) +
             " has_max=" +
             std::string(detail::bool_text(dep.has_max)) +
             " max_exclusive=" +
             semver_text(dep.max_version_exclusive) +
             " optional=" + detail::bool_text(dep.optional) + "\n";
    for (Permission permission : mod.requested_permissions)
      out += "permission name=" +
             std::string(permission_name(permission)) + "\n";
  }
  out += "grants count=" + std::to_string(panel.grants.size()) +
         "\n";
  for (const PermissionGrant& grant : panel.grants)
    out += "grant mod_id=" + detail::escape(grant.mod_id) +
           " permission=" + permission_name(grant.permission) +
           " decision=" + decision_name(grant.decision) +
           " justification=" + detail::escape(grant.justification) +
           "\n";
  return result;
}

// Strict, transactional parse: on any refusal the
// target panel is left untouched.
inline std::string deserialize_panel(const std::string& text,
                                     ModPanel* panel) {
  const std::vector<std::string> lines = detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string("ModDeserializeInvalid:line=") +
           std::to_string(cursor + 1) + ":reason=" + reason;
  };
  const auto next_fields =
      [&lines, &cursor](const char* tag, std::size_t field_count,
                        std::vector<std::string>* fields) {
        if (cursor >= lines.size()) return false;
        *fields = detail::split_fields(lines[cursor]);
        if (fields->size() != field_count + 1 ||
            (*fields)[0] != tag)
          return false;
        ++cursor;
        return true;
      };
  if (lines.size() < 2 || lines[0] != "mod71-panel v1")
    return "ModDeserializeInvalid:line=1:reason=header";
  if (lines[1] != "loaded=false")
    return "ModDeserializeInvalid:line=2:reason=loaded_not_false";
  cursor = 2;
  ModPanel next;
  next.mods.clear();
  next.grants.clear();
  std::vector<std::string> fields;
  std::string value;
  std::uint64_t u64 = 0;
  const auto bool_field = [&fields, &value](std::size_t index,
                                            const char* key,
                                            bool* out) {
    return detail::field_value(fields, index, key, &value) &&
           detail::parse_bool(value, out);
  };
  const auto count_field = [&fields, &value, &u64](
                               std::size_t index, const char* key,
                               std::uint64_t* out) {
    if (!detail::field_value(fields, index, key, &value) ||
        !detail::parse_u64(value, &u64) || u64 > 100000)
      return false;
    *out = u64;
    return true;
  };
  const auto semver_field = [&fields, &value](
                                std::size_t index, const char* key,
                                SemVer* out) {
    return detail::field_value(fields, index, key, &value) &&
           parse_semver(value, out);
  };
  const auto text_field = [&fields, &value](
                              std::size_t index, const char* key,
                              std::string* out) {
    return detail::field_value(fields, index, key, &value) &&
           detail::unescape(value, out);
  };
  if (!next_fields("engine", 2, &fields) ||
      !semver_field(1, "version", &next.engine_version) ||
      !detail::field_value(fields, 2, "default_decision", &value) ||
      !detail::decision_from(value, &next.default_decision))
    return fail("engine_line");
  std::uint64_t mod_count = 0;
  if (!next_fields("mods", 1, &fields) ||
      !count_field(1, "count", &mod_count))
    return fail("mods_line");
  for (std::uint64_t i = 0; i < mod_count; ++i) {
    ModManifest mod;
    std::uint64_t dep_count = 0;
    std::uint64_t perm_count = 0;
    if (!next_fields("mod", 10, &fields) ||
        !text_field(1, "mod_id", &mod.mod_id) ||
        !text_field(2, "display_name", &mod.display_name) ||
        !semver_field(3, "version", &mod.version) ||
        !semver_field(4, "engine_min", &mod.engine_min) ||
        !bool_field(5, "has_engine_max", &mod.has_engine_max) ||
        !semver_field(6, "engine_max_exclusive",
                      &mod.engine_max_exclusive) ||
        !text_field(7, "entry_point", &mod.entry_point) ||
        !bool_field(8, "enabled", &mod.enabled) ||
        !count_field(9, "dependencies", &dep_count) ||
        !count_field(10, "permissions", &perm_count))
      return fail("mod_line");
    for (std::uint64_t d = 0; d < dep_count; ++d) {
      ModDependency dep;
      if (!next_fields("dependency", 5, &fields) ||
          !text_field(1, "mod_id", &dep.mod_id) ||
          !semver_field(2, "min", &dep.min_version) ||
          !bool_field(3, "has_max", &dep.has_max) ||
          !semver_field(4, "max_exclusive",
                        &dep.max_version_exclusive) ||
          !bool_field(5, "optional", &dep.optional))
        return fail("dependency_line");
      mod.dependencies.push_back(dep);
    }
    for (std::uint64_t p = 0; p < perm_count; ++p) {
      Permission permission;
      if (!next_fields("permission", 1, &fields) ||
          !detail::field_value(fields, 1, "name", &value) ||
          !detail::permission_from(value, &permission))
        return fail("permission_line");
      mod.requested_permissions.push_back(permission);
    }
    next.mods.push_back(mod);
  }
  std::uint64_t grant_count = 0;
  if (!next_fields("grants", 1, &fields) ||
      !count_field(1, "count", &grant_count))
    return fail("grants_line");
  for (std::uint64_t i = 0; i < grant_count; ++i) {
    PermissionGrant grant;
    if (!next_fields("grant", 4, &fields) ||
        !text_field(1, "mod_id", &grant.mod_id) ||
        !detail::field_value(fields, 2, "permission", &value) ||
        !detail::permission_from(value, &grant.permission) ||
        !detail::field_value(fields, 3, "decision", &value) ||
        !detail::decision_from(value, &grant.decision) ||
        !text_field(4, "justification", &grant.justification))
      return fail("grant_line");
    next.grants.push_back(grant);
  }
  if (cursor != lines.size()) return fail("trailing_lines");
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

}  // namespace wf::editor::mod71
