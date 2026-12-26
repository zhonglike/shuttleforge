#pragma once

// Shuttleforge editor step 8 (fifty-eighth cut,
// 2026-12-26): plugin system, data layer. Owns plugin
// manifests only: field validation by name, semantic
// version parsing and precedence comparison, a permission
// enum checked against a deny policy, and dependency
// resolution producing a deterministic topological load
// order with missing / too-old / cyclic dependencies
// refused by name (the cycle path is spelled out).
// Header-only; no plugin code is loaded or executed here,
// and real-window plugin UI / dynamic loading / sandbox
// enforcement NOT_VERIFIED.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace wf::editor::plugin58 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kDynamicLoadVerified = false;
inline constexpr bool kSandboxVerified = false;
inline constexpr std::uint32_t kMinApiVersion = 1;
inline constexpr std::uint32_t kMaxApiVersion = 3;
inline constexpr std::size_t kMaxPlugins = 256;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr std::size_t kMaxNameLength = 128;
inline constexpr std::size_t kMaxDescriptionLength = 1024;
inline constexpr std::size_t kMaxDependencies = 32;

// ---- semantic versions -----------------------------------

struct SemVer {
  std::uint32_t major = 0;
  std::uint32_t minor = 0;
  std::uint32_t patch = 0;
  // Dot-separated prerelease identifiers; empty = release.
  // Build metadata (+...) is validated but not stored: it
  // never affects precedence.
  std::vector<std::string> prerelease;
  bool operator==(const SemVer& o) const {
    return major == o.major && minor == o.minor &&
           patch == o.patch && prerelease == o.prerelease;
  }
};

namespace detail {
inline bool is_digit(char c) { return c >= '0' && c <= '9'; }
inline bool is_ident_char(char c) {
  return is_digit(c) || (c >= 'a' && c <= 'z') ||
         (c >= 'A' && c <= 'Z') || c == '-';
}
inline bool all_digits(const std::string& s) {
  if (s.empty()) return false;
  for (char c : s)
    if (!is_digit(c)) return false;
  return true;
}
// Strict numeric component: digits only, no leading zero
// unless the component is exactly "0", fits in uint32.
inline bool parse_component(const std::string& s,
                            std::uint32_t* out) {
  if (!all_digits(s)) return false;
  if (s.size() > 1 && s[0] == '0') return false;
  std::uint64_t v = 0;
  for (char c : s) {
    v = v * 10 + static_cast<std::uint64_t>(c - '0');
    if (v > 0xffffffffull) return false;
  }
  *out = static_cast<std::uint32_t>(v);
  return true;
}
inline std::vector<std::string> split_dots(
    const std::string& s) {
  std::vector<std::string> parts;
  std::size_t start = 0;
  while (true) {
    const std::size_t dot = s.find('.', start);
    if (dot == std::string::npos) {
      parts.push_back(s.substr(start));
      break;
    }
    parts.push_back(s.substr(start, dot - start));
    start = dot + 1;
  }
  return parts;
}
}  // namespace detail

// Parse "MAJOR.MINOR.PATCH[-prerelease][+build]".
// Returns "" on success, else a named refusal; `out` is
// untouched on refusal.
inline std::string parse_semver(const std::string& text,
                                SemVer* out) {
  const std::string bad = "PluginVersionInvalid:version=" + text;
  if (text.empty()) return bad;
  std::string core = text;
  const std::size_t plus = core.find('+');
  if (plus != std::string::npos) {
    const std::string build = core.substr(plus + 1);
    core = core.substr(0, plus);
    if (build.empty()) return bad;
    for (const std::string& id : detail::split_dots(build)) {
      if (id.empty()) return bad;
      for (char c : id)
        if (!detail::is_ident_char(c)) return bad;
    }
  }
  std::vector<std::string> prerelease;
  const std::size_t dash = core.find('-');
  if (dash != std::string::npos) {
    const std::string pre = core.substr(dash + 1);
    core = core.substr(0, dash);
    if (pre.empty()) return bad;
    for (const std::string& id : detail::split_dots(pre)) {
      if (id.empty()) return bad;
      for (char c : id)
        if (!detail::is_ident_char(c)) return bad;
      // Numeric prerelease identifiers: no leading zeros.
      if (detail::all_digits(id) && id.size() > 1 &&
          id[0] == '0')
        return bad;
      prerelease.push_back(id);
    }
  }
  const std::vector<std::string> parts =
      detail::split_dots(core);
  if (parts.size() != 3) return bad;
  SemVer v;
  if (!detail::parse_component(parts[0], &v.major) ||
      !detail::parse_component(parts[1], &v.minor) ||
      !detail::parse_component(parts[2], &v.patch))
    return bad;
  v.prerelease = std::move(prerelease);
  if (out) *out = std::move(v);
  return "";
}

inline std::string semver_to_string(const SemVer& v) {
  std::string s = std::to_string(v.major) + "." +
                  std::to_string(v.minor) + "." +
                  std::to_string(v.patch);
  if (!v.prerelease.empty()) {
    s += "-";
    for (std::size_t i = 0; i < v.prerelease.size(); ++i) {
      if (i) s += ".";
      s += v.prerelease[i];
    }
  }
  return s;
}

// Precedence per semver.org: numeric core first; a release
// outranks any of its prereleases; prerelease identifiers
// compare numerically when both numeric (numeric <
// alphanumeric), else lexically; a shorter identifier list
// that is a prefix of a longer one ranks lower.
inline int compare_semver(const SemVer& a, const SemVer& b) {
  if (a.major != b.major) return a.major < b.major ? -1 : 1;
  if (a.minor != b.minor) return a.minor < b.minor ? -1 : 1;
  if (a.patch != b.patch) return a.patch < b.patch ? -1 : 1;
  if (a.prerelease.empty() && b.prerelease.empty()) return 0;
  if (a.prerelease.empty()) return 1;
  if (b.prerelease.empty()) return -1;
  const std::size_t n =
      std::min(a.prerelease.size(), b.prerelease.size());
  for (std::size_t i = 0; i < n; ++i) {
    const std::string& x = a.prerelease[i];
    const std::string& y = b.prerelease[i];
    if (x == y) continue;
    const bool xn = detail::all_digits(x);
    const bool yn = detail::all_digits(y);
    if (xn && yn) {
      // No leading zeros, so length then lexical = numeric.
      if (x.size() != y.size())
        return x.size() < y.size() ? -1 : 1;
      return x < y ? -1 : 1;
    }
    if (xn != yn) return xn ? -1 : 1;
    return x < y ? -1 : 1;
  }
  if (a.prerelease.size() == b.prerelease.size()) return 0;
  return a.prerelease.size() < b.prerelease.size() ? -1 : 1;
}

// ---- permissions -----------------------------------------

enum class Permission {
  EditorUi,        // add panels / menu entries
  SceneRead,       // read the open scene
  SceneWrite,      // modify the open scene
  ProjectRead,     // read project files
  ProjectWrite,    // write project files
  FilesystemRead,  // read outside the project
  FilesystemWrite, // write outside the project
  Network,         // outbound network access
  ProcessExec,     // spawn external processes
  Clipboard,       // read/write the clipboard
};

inline const char* permission_name(Permission p) {
  switch (p) {
    case Permission::EditorUi: return "editor_ui";
    case Permission::SceneRead: return "scene_read";
    case Permission::SceneWrite: return "scene_write";
    case Permission::ProjectRead: return "project_read";
    case Permission::ProjectWrite: return "project_write";
    case Permission::FilesystemRead: return "filesystem_read";
    case Permission::FilesystemWrite:
      return "filesystem_write";
    case Permission::Network: return "network";
    case Permission::ProcessExec: return "process_exec";
    case Permission::Clipboard: return "clipboard";
  }
  return "?";
}

// Default deny policy: the two permissions that escape the
// project sandbox are refused unless the host explicitly
// builds a policy without them.
struct PermissionPolicy {
  std::vector<Permission> denied = {Permission::ProcessExec,
                                    Permission::FilesystemWrite};
  bool allows(Permission p) const {
    return std::find(denied.begin(), denied.end(), p) ==
           denied.end();
  }
};

// ---- manifests -------------------------------------------

struct Dependency {
  std::string plugin_id;
  std::string min_version;  // semver text, inclusive
};

struct Manifest {
  std::string id;           // slug, see validate_manifest
  std::string name;         // display name, non-empty
  std::string version;      // semver text
  std::uint32_t api_version = 0;
  std::string entry;        // relative entry path, no ".."
  std::string description;  // optional, length-capped
  std::vector<Permission> permissions;
  std::vector<Dependency> dependencies;
};

inline bool valid_plugin_id(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength) return false;
  const char first = id[0];
  if (!(first >= 'a' && first <= 'z')) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    detail::is_digit(c) || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  if (id.back() == '.' || id.back() == '-' || id.back() == '_')
    return false;
  return id.find("..") == std::string::npos;
}

// Field validation only (no policy, no cross-plugin
// checks). Returns "" or the first named refusal.
inline std::string validate_manifest(const Manifest& m) {
  if (!valid_plugin_id(m.id))
    return "PluginIdInvalid:id=" + m.id;
  const bool name_blank =
      m.name.find_first_not_of(" \t\r\n") == std::string::npos;
  if (name_blank || m.name.size() > kMaxNameLength)
    return "PluginNameInvalid:id=" + m.id;
  SemVer v;
  const std::string verr = parse_semver(m.version, &v);
  if (!verr.empty()) return verr + ":id=" + m.id;
  if (m.api_version < kMinApiVersion ||
      m.api_version > kMaxApiVersion)
    return "PluginApiVersionUnsupported:id=" + m.id +
           ":api_version=" + std::to_string(m.api_version) +
           ":supported=" + std::to_string(kMinApiVersion) +
           ".." + std::to_string(kMaxApiVersion);
  if (m.entry.empty() || m.entry.front() == '/' ||
      m.entry.front() == '\\' ||
      m.entry.find("..") != std::string::npos ||
      m.entry.find(':') != std::string::npos ||
      m.entry.find('\\') != std::string::npos)
    return "PluginEntryInvalid:id=" + m.id +
           ":entry=" + m.entry;
  if (m.description.size() > kMaxDescriptionLength)
    return "PluginDescriptionTooLong:id=" + m.id;
  for (std::size_t i = 0; i < m.permissions.size(); ++i)
    for (std::size_t j = i + 1; j < m.permissions.size(); ++j)
      if (m.permissions[i] == m.permissions[j])
        return "PluginPermissionDuplicate:id=" + m.id +
               ":permission=" +
               permission_name(m.permissions[i]);
  if (m.dependencies.size() > kMaxDependencies)
    return "PluginDependencyCountInvalid:id=" + m.id +
           ":count=" + std::to_string(m.dependencies.size());
  for (std::size_t i = 0; i < m.dependencies.size(); ++i) {
    const Dependency& d = m.dependencies[i];
    if (!valid_plugin_id(d.plugin_id))
      return "PluginDependencyIdInvalid:id=" + m.id +
             ":dependency=" + d.plugin_id;
    if (d.plugin_id == m.id)
      return "PluginDependencySelf:id=" + m.id;
    SemVer dv;
    const std::string derr = parse_semver(d.min_version, &dv);
    if (!derr.empty())
      return "PluginDependencyVersionInvalid:id=" + m.id +
             ":dependency=" + d.plugin_id +
             ":min_version=" + d.min_version;
    for (std::size_t j = i + 1; j < m.dependencies.size();
         ++j)
      if (m.dependencies[j].plugin_id == d.plugin_id)
        return "PluginDependencyDuplicate:id=" + m.id +
               ":dependency=" + d.plugin_id;
  }
  return "";
}

// ---- catalog + load order --------------------------------

struct LoadOrderResult {
  std::string error;
  std::vector<std::string> order;  // plugin ids, deps first
  bool ok() const { return error.empty(); }
};

class PluginCatalog {
 public:
  explicit PluginCatalog(PermissionPolicy policy = {})
      : policy_(std::move(policy)) {}

  // Validate fields, enforce the permission policy, refuse
  // duplicate ids. Refusals leave the catalog untouched.
  std::string add(Manifest manifest) {
    const std::string err = validate_manifest(manifest);
    if (!err.empty()) return err;
    for (Permission p : manifest.permissions)
      if (!policy_.allows(p))
        return "PluginPermissionDenied:id=" + manifest.id +
               ":permission=" + permission_name(p);
    if (find(manifest.id) != nullptr)
      return "PluginIdDuplicate:id=" + manifest.id;
    if (manifests_.size() >= kMaxPlugins)
      return "PluginCatalogFull:count=" +
             std::to_string(manifests_.size());
    manifests_.push_back(std::move(manifest));
    ++revision_;
    return "";
  }

  bool remove(const std::string& id) {
    for (std::size_t i = 0; i < manifests_.size(); ++i)
      if (manifests_[i].id == id) {
        manifests_.erase(manifests_.begin() +
                         static_cast<std::ptrdiff_t>(i));
        ++revision_;
        return true;
      }
    return false;
  }

  const Manifest* find(const std::string& id) const {
    for (const Manifest& m : manifests_)
      if (m.id == id) return &m;
    return nullptr;
  }
  std::size_t size() const { return manifests_.size(); }
  std::uint64_t revision() const { return revision_; }
  const PermissionPolicy& policy() const { return policy_; }

  // Deterministic topological order: dependencies before
  // dependents, lexicographically smallest ready id first.
  // Missing dependencies, dependencies below their minimum
  // version, and cycles are refused by name; on refusal
  // `order` is empty.
  LoadOrderResult resolve_load_order() const {
    LoadOrderResult out;
    // Cross checks first, in id order for determinism.
    std::vector<const Manifest*> sorted;
    for (const Manifest& m : manifests_) sorted.push_back(&m);
    std::sort(sorted.begin(), sorted.end(),
              [](const Manifest* a, const Manifest* b) {
                return a->id < b->id;
              });
    for (const Manifest* m : sorted) {
      for (const Dependency& d : m->dependencies) {
        const Manifest* dep = find(d.plugin_id);
        if (dep == nullptr) {
          out.error = "PluginDependencyMissing:id=" + m->id +
                      ":dependency=" + d.plugin_id;
          return out;
        }
        SemVer have, want;
        (void)parse_semver(dep->version, &have);
        (void)parse_semver(d.min_version, &want);
        if (compare_semver(have, want) < 0) {
          out.error =
              "PluginDependencyVersionTooOld:id=" + m->id +
              ":dependency=" + d.plugin_id +
              ":have=" + dep->version +
              ":need>=" + d.min_version;
          return out;
        }
      }
    }
    // Kahn's algorithm with a lexicographically ordered
    // ready set.
    std::vector<std::string> done;
    std::vector<std::string> remaining;
    for (const Manifest* m : sorted) remaining.push_back(m->id);
    auto is_done = [&done](const std::string& id) {
      return std::find(done.begin(), done.end(), id) !=
             done.end();
    };
    while (!remaining.empty()) {
      std::string pick;
      for (const std::string& id : remaining) {
        const Manifest* m = find(id);
        bool ready = true;
        for (const Dependency& d : m->dependencies)
          if (!is_done(d.plugin_id)) ready = false;
        if (ready) {
          pick = id;  // remaining is id-sorted
          break;
        }
      }
      if (pick.empty()) {
        out.error = "PluginDependencyCycle:cycle=" +
                    cycle_path(remaining);
        return out;
      }
      done.push_back(pick);
      remaining.erase(std::find(remaining.begin(),
                                remaining.end(), pick));
    }
    out.order = std::move(done);
    return out;
  }

 private:
  // Walk dependency edges inside `remaining` until a node
  // repeats; report "a->b->a". Every remaining node has at
  // least one unmet dependency inside the set (Kahn
  // stalled), so the walk must repeat.
  std::string cycle_path(
      const std::vector<std::string>& remaining) const {
    std::vector<std::string> path;
    std::string cur = remaining.front();
    while (std::find(path.begin(), path.end(), cur) ==
           path.end()) {
      path.push_back(cur);
      const Manifest* m = find(cur);
      std::string next;
      for (const Dependency& d : m->dependencies)
        if (std::find(remaining.begin(), remaining.end(),
                      d.plugin_id) != remaining.end()) {
          next = d.plugin_id;
          break;
        }
      if (next.empty()) break;  // unreachable when stalled
      cur = next;
    }
    const auto it = std::find(path.begin(), path.end(), cur);
    std::string s;
    for (auto i = it; i != path.end(); ++i) {
      if (!s.empty()) s += "->";
      s += *i;
    }
    if (!s.empty()) s += "->" + cur;
    return s;
  }

  PermissionPolicy policy_;
  std::vector<Manifest> manifests_;
  std::uint64_t revision_ = 0;
};

inline std::string describe_catalog(const PluginCatalog& c) {
  return "PluginCatalog plugins=" + std::to_string(c.size()) +
         " revision=" + std::to_string(c.revision()) +
         " real_window=NOT_VERIFIED dynamic_load=NOT_VERIFIED"
         " sandbox=NOT_VERIFIED";
}

}  // namespace wf::editor::plugin58
