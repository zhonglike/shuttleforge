// Shuttleforge AICL script-package manifest data layer
// (2026-12-25, ninth cut). A package is a named, semver-
// versioned bundle of AICL scripts (.aicl / .aijs, the
// two spellings of the one format) with content hashes
// locked in the manifest, plus dependencies on other
// packages under version constraints (^ / ~ / exact).
// This header is data only: manifest validation, a
// deterministic dependency resolution (topological load
// order, dependencies first, lexicographic tie-break so
// the same input set always yields the same order), and
// a strict text serialization round-trip. Named errors
// throughout, never silent repair; a malformed manifest
// text is refused and the output is left untouched.
//
// Explicitly NOT here: no network download or registry
// fetch (package sources are local data handed in by the
// caller), no script execution, and no online ASK/THINK
// -- the A3 online channel still needs owner
// authorization and a package manifest cannot widen it.
#pragma once

#include <algorithm>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace wf::framework {

// ---- semver (strict MAJOR.MINOR.PATCH, no prerelease) --
struct AiclSemVer {
  int major = 0;
  int minor = 0;
  int patch = 0;
  std::string to_string() const {
    return std::to_string(major) + "." +
           std::to_string(minor) + "." +
           std::to_string(patch);
  }
};
inline int aicl_semver_compare(const AiclSemVer& a,
                               const AiclSemVer& b) {
  if (a.major != b.major) return a.major < b.major ? -1 : 1;
  if (a.minor != b.minor) return a.minor < b.minor ? -1 : 1;
  if (a.patch != b.patch) return a.patch < b.patch ? -1 : 1;
  return 0;
}
inline bool operator==(const AiclSemVer& a,
                       const AiclSemVer& b) {
  return aicl_semver_compare(a, b) == 0;
}
inline bool operator<(const AiclSemVer& a,
                      const AiclSemVer& b) {
  return aicl_semver_compare(a, b) < 0;
}

// Returns "" and fills `out`, or a named refusal and
// leaves `out` untouched. Leading zeros, signs, missing
// parts and prerelease/build suffixes are all refused:
// a manifest version must be exactly comparable.
inline std::string aicl_parse_semver(const std::string& text,
                                     AiclSemVer& out) {
  const std::string bad =
      "AICL_PACKAGE_VERSION_INVALID:" + text;
  std::vector<std::string> parts;
  std::size_t pos = 0;
  while (true) {
    const std::size_t dot = text.find('.', pos);
    parts.push_back(text.substr(
        pos, dot == std::string::npos ? std::string::npos
                                      : dot - pos));
    if (dot == std::string::npos) break;
    pos = dot + 1;
  }
  if (parts.size() != 3) return bad;
  int values[3] = {0, 0, 0};
  for (int i = 0; i < 3; ++i) {
    const std::string& p = parts[static_cast<std::size_t>(i)];
    if (p.empty() || p.size() > 9) return bad;
    if (p.size() > 1 && p[0] == '0') return bad;
    long v = 0;
    for (char c : p) {
      if (c < '0' || c > '9') return bad;
      v = v * 10 + (c - '0');
    }
    values[i] = static_cast<int>(v);
  }
  out = {values[0], values[1], values[2]};
  return "";
}

// ---- version constraints: ^ / ~ / exact (= or bare) ---
struct AiclVersionConstraint {
  enum class Kind { Exact, Caret, Tilde };
  Kind kind = Kind::Exact;
  AiclSemVer base;
  std::string raw;
  // Caret: >= base, below the next breaking release
  // (major+1; for 0.x, minor+1; for 0.0.x, patch+1).
  // Tilde: >= base, below minor+1. Exact: equal only.
  bool satisfied_by(const AiclSemVer& v) const {
    if (aicl_semver_compare(v, base) < 0) return false;
    switch (kind) {
      case Kind::Exact:
        return v == base;
      case Kind::Tilde:
        return v.major == base.major &&
               v.minor == base.minor;
      case Kind::Caret:
        if (base.major > 0) return v.major == base.major;
        if (base.minor > 0)
          return v.major == 0 && v.minor == base.minor;
        return v == base;
    }
    return false;
  }
};
inline std::string aicl_parse_constraint(
    const std::string& text, AiclVersionConstraint& out) {
  const std::string bad =
      "AICL_PACKAGE_CONSTRAINT_INVALID:" + text;
  if (text.empty()) return bad;
  AiclVersionConstraint parsed;
  parsed.raw = text;
  std::string version = text;
  if (text[0] == '^') {
    parsed.kind = AiclVersionConstraint::Kind::Caret;
    version = text.substr(1);
  } else if (text[0] == '~') {
    parsed.kind = AiclVersionConstraint::Kind::Tilde;
    version = text.substr(1);
  } else if (text[0] == '=') {
    parsed.kind = AiclVersionConstraint::Kind::Exact;
    version = text.substr(1);
  } else {
    parsed.kind = AiclVersionConstraint::Kind::Exact;
  }
  if (!aicl_parse_semver(version, parsed.base).empty())
    return bad;
  out = parsed;
  return "";
}

// ---- manifest ------------------------------------------
struct AiclScriptEntry {
  std::string path;          // package-relative .aicl/.aijs
  std::string content_hash;  // locked SHA-256 hex (64 lower)
};
struct AiclPackageDependency {
  std::string name;
  std::string constraint;  // ^x.y.z / ~x.y.z / x.y.z
};
struct AiclPackageManifest {
  std::string name;
  std::string version;  // semver text, validated on use
  std::vector<AiclScriptEntry> scripts;
  std::vector<AiclPackageDependency> dependencies;
};

inline bool aicl_package_name_valid(const std::string& name) {
  if (name.empty() || name.size() > 64) return false;
  auto alnum = [](char c) {
    return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
  };
  if (!alnum(name[0])) return false;
  for (char c : name)
    if (!alnum(c) && c != '-' && c != '_') return false;
  return true;
}
inline bool aicl_script_hash_valid(const std::string& hash) {
  if (hash.size() != 64) return false;
  for (char c : hash) {
    const bool ok = (c >= '0' && c <= '9') ||
                    (c >= 'a' && c <= 'f');
    if (!ok) return false;
  }
  return true;
}

// Structural validation of one manifest. Returns "" or
// the first named refusal (deterministic field order).
inline std::string aicl_validate_manifest(
    const AiclPackageManifest& m) {
  if (!aicl_package_name_valid(m.name))
    return "AICL_PACKAGE_NAME_INVALID:" + m.name;
  AiclSemVer version;
  const std::string verr = aicl_parse_semver(m.version, version);
  if (!verr.empty()) return verr;
  for (std::size_t i = 0; i < m.scripts.size(); ++i) {
    const AiclScriptEntry& s = m.scripts[i];
    const bool ext_ok =
        (s.path.size() > 5 &&
         s.path.compare(s.path.size() - 5, 5, ".aicl") == 0) ||
        (s.path.size() > 5 &&
         s.path.compare(s.path.size() - 5, 5, ".aijs") == 0);
    if (!ext_ok)
      return "AICL_PACKAGE_SCRIPT_EXTENSION_INVALID:" + s.path;
    // Package-relative only: no absolute paths, no parent
    // escapes, no backslashes, no empty segments.
    if (s.path.front() == '/' ||
        s.path.find('\\') != std::string::npos ||
        s.path.find("//") != std::string::npos ||
        s.path.find("../") != std::string::npos ||
        s.path.compare(0, 3, "../") == 0 ||
        (s.path.size() >= 3 &&
         s.path.compare(s.path.size() - 3, 3, "/..") == 0))
      return "AICL_PACKAGE_SCRIPT_PATH_INVALID:" + s.path;
    if (!aicl_script_hash_valid(s.content_hash))
      return "AICL_PACKAGE_SCRIPT_HASH_INVALID:" + s.path;
    for (std::size_t j = i + 1; j < m.scripts.size(); ++j)
      if (m.scripts[j].path == s.path)
        return "AICL_PACKAGE_DUPLICATE_SCRIPT_PATH:" + s.path;
  }
  for (std::size_t i = 0; i < m.dependencies.size(); ++i) {
    const AiclPackageDependency& d = m.dependencies[i];
    if (!aicl_package_name_valid(d.name))
      return "AICL_PACKAGE_DEPENDENCY_NAME_INVALID:" + d.name;
    if (d.name == m.name)
      return "AICL_PACKAGE_SELF_DEPENDENCY:" + m.name;
    AiclVersionConstraint constraint;
    const std::string cerr =
        aicl_parse_constraint(d.constraint, constraint);
    if (!cerr.empty()) return cerr;
    for (std::size_t j = i + 1; j < m.dependencies.size(); ++j)
      if (m.dependencies[j].name == d.name)
        return "AICL_PACKAGE_DUPLICATE_DEPENDENCY:" + m.name +
               "->" + d.name;
  }
  return "";
}

// ---- resolution ----------------------------------------
struct AiclPackageResolveResult {
  std::string error;
  // Package names, dependencies before dependents.
  std::vector<std::string> load_order;
  bool ok() const { return error.empty(); }
};

// Resolve a set of manifests (one version per package
// name) into a deterministic load order. Conflicts are
// named: duplicate package, duplicate script path across
// packages, missing dependency, version constraint not
// satisfied by the provided version, dependency cycle
// (reported as a deterministic a->b->a path).
inline AiclPackageResolveResult aicl_resolve_packages(
    const std::vector<AiclPackageManifest>& manifests) {
  AiclPackageResolveResult out;
  for (const AiclPackageManifest& m : manifests) {
    const std::string err = aicl_validate_manifest(m);
    if (!err.empty()) {
      out.error = err;
      return out;
    }
  }
  // Deterministic processing order regardless of input
  // order: sort indices by package name.
  std::vector<std::size_t> order(manifests.size());
  for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
  std::sort(order.begin(), order.end(),
            [&manifests](std::size_t a, std::size_t b) {
              return manifests[a].name < manifests[b].name;
            });
  auto find = [&manifests](
                  const std::string& name) -> const
      AiclPackageManifest* {
    for (const AiclPackageManifest& m : manifests)
      if (m.name == name) return &m;
    return nullptr;
  };
  for (std::size_t i = 1; i < order.size(); ++i) {
    if (manifests[order[i]].name ==
        manifests[order[i - 1]].name) {
      out.error = "AICL_PACKAGE_DUPLICATE_PACKAGE:" +
                  manifests[order[i]].name;
      return out;
    }
  }
  // Script paths are unique across the whole set: two
  // packages may not both claim the same script path.
  std::vector<std::string> seen_paths;
  for (std::size_t idx : order) {
    for (const AiclScriptEntry& s : manifests[idx].scripts) {
      if (std::find(seen_paths.begin(), seen_paths.end(),
                    s.path) != seen_paths.end()) {
        out.error =
            "AICL_PACKAGE_DUPLICATE_SCRIPT_PATH:" + s.path;
        return out;
      }
      seen_paths.push_back(s.path);
    }
  }
  for (std::size_t idx : order) {
    const AiclPackageManifest& m = manifests[idx];
    std::vector<AiclPackageDependency> deps = m.dependencies;
    std::sort(deps.begin(), deps.end(),
              [](const AiclPackageDependency& a,
                 const AiclPackageDependency& b) {
                return a.name < b.name;
              });
    for (const AiclPackageDependency& d : deps) {
      const AiclPackageManifest* dep = find(d.name);
      if (dep == nullptr) {
        out.error = "AICL_PACKAGE_DEPENDENCY_MISSING:" +
                    m.name + "->" + d.name;
        return out;
      }
      AiclVersionConstraint constraint;
      aicl_parse_constraint(d.constraint, constraint);
      AiclSemVer have;
      aicl_parse_semver(dep->version, have);
      if (!constraint.satisfied_by(have)) {
        out.error = "AICL_PACKAGE_VERSION_CONFLICT:" + m.name +
                    " requires " + d.name + " " +
                    d.constraint + " have " + dep->version;
        return out;
      }
    }
  }
  // Kahn topological sort; among ready packages always
  // take the lexicographically smallest name next.
  std::vector<std::string> remaining;
  for (std::size_t idx : order)
    remaining.push_back(manifests[idx].name);
  std::vector<std::string> done;
  auto is_done = [&done](const std::string& name) {
    return std::find(done.begin(), done.end(), name) !=
           done.end();
  };
  while (!remaining.empty()) {
    std::string pick;
    for (const std::string& name : remaining) {
      const AiclPackageManifest* m = find(name);
      bool ready = true;
      for (const AiclPackageDependency& d : m->dependencies)
        if (!is_done(d.name)) ready = false;
      if (ready) {
        pick = name;  // remaining is name-sorted
        break;
      }
    }
    if (pick.empty()) {
      // Cycle: walk smallest-name edges from the smallest
      // remaining package until a name repeats.
      std::string cur = remaining.front();
      std::vector<std::string> path;
      while (std::find(path.begin(), path.end(), cur) ==
             path.end()) {
        path.push_back(cur);
        const AiclPackageManifest* m = find(cur);
        std::string next;
        for (const AiclPackageDependency& d : m->dependencies)
          if (!is_done(d.name) &&
              (next.empty() || d.name < next))
            next = d.name;
        cur = next;  // a stuck node always has a stuck dep
      }
      std::string cycle;
      bool in_cycle = false;
      for (const std::string& n : path) {
        if (n == cur) in_cycle = true;
        if (in_cycle) {
          if (!cycle.empty()) cycle += "->";
          cycle += n;
        }
      }
      cycle += "->" + cur;
      out.error = "AICL_PACKAGE_DEPENDENCY_CYCLE:" + cycle;
      return out;
    }
    done.push_back(pick);
    remaining.erase(std::remove(remaining.begin(),
                                remaining.end(), pick),
                    remaining.end());
  }
  out.load_order = done;
  return out;
}

// ---- serialization -------------------------------------
// Line format (strict; unknown keys refused):
//   wf-aicl-package 1
//   name=<name>
//   version=<semver>
//   script=<path> <sha256hex>
//   dependency=<name> <constraint>
//   end
inline std::string aicl_serialize_manifest(
    const AiclPackageManifest& m) {
  std::string out = "wf-aicl-package 1\n";
  out += "name=" + m.name + "\n";
  out += "version=" + m.version + "\n";
  for (const AiclScriptEntry& s : m.scripts)
    out += "script=" + s.path + " " + s.content_hash + "\n";
  for (const AiclPackageDependency& d : m.dependencies)
    out += "dependency=" + d.name + " " + d.constraint + "\n";
  out += "end\n";
  return out;
}

// Parse into `out` only on full success (including
// manifest validation); any malformed line, unknown
// field, missing field or invalid value is a named
// refusal and `out` is left untouched.
inline std::string aicl_deserialize_manifest(
    const std::string& text, AiclPackageManifest& out) {
  AiclPackageManifest parsed;
  bool header = false;
  bool have_name = false;
  bool have_version = false;
  bool ended = false;
  std::size_t pos = 0;
  while (pos < text.size()) {
    const std::size_t nl = text.find('\n', pos);
    std::string line = text.substr(
        pos, nl == std::string::npos ? std::string::npos
                                     : nl - pos);
    pos = nl == std::string::npos ? text.size() : nl + 1;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.empty()) continue;
    if (ended) return "AICL_PACKAGE_TRAILING_CONTENT:" + line;
    if (!header) {
      if (line != "wf-aicl-package 1")
        return "AICL_PACKAGE_BAD_HEADER";
      header = true;
      continue;
    }
    if (line == "end") {
      ended = true;
      continue;
    }
    const std::size_t eq = line.find('=');
    if (eq == std::string::npos)
      return "AICL_PACKAGE_BAD_LINE:" + line;
    const std::string key = line.substr(0, eq);
    const std::string rest = line.substr(eq + 1);
    if (key == "name") {
      if (have_name) return "AICL_PACKAGE_DUPLICATE_FIELD:name";
      have_name = true;
      parsed.name = rest;
    } else if (key == "version") {
      if (have_version)
        return "AICL_PACKAGE_DUPLICATE_FIELD:version";
      have_version = true;
      parsed.version = rest;
    } else if (key == "script") {
      const std::size_t sp = rest.find(' ');
      if (sp == std::string::npos)
        return "AICL_PACKAGE_BAD_LINE:" + line;
      parsed.scripts.push_back(
          {rest.substr(0, sp), rest.substr(sp + 1)});
    } else if (key == "dependency") {
      const std::size_t sp = rest.find(' ');
      if (sp == std::string::npos)
        return "AICL_PACKAGE_BAD_LINE:" + line;
      parsed.dependencies.push_back(
          {rest.substr(0, sp), rest.substr(sp + 1)});
    } else {
      return "AICL_PACKAGE_UNKNOWN_FIELD:" + key;
    }
  }
  if (!header) return "AICL_PACKAGE_BAD_HEADER";
  if (!ended) return "AICL_PACKAGE_MISSING_END";
  if (!have_name) return "AICL_PACKAGE_MISSING_FIELD:name";
  if (!have_version)
    return "AICL_PACKAGE_MISSING_FIELD:version";
  const std::string err = aicl_validate_manifest(parsed);
  if (!err.empty()) return err;
  out = std::move(parsed);
  return "";
}

}  // namespace wf::framework
