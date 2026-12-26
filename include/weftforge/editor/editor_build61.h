#pragma once

// Shuttleforge editor step 11 (sixty-first cut,
// 2026-12-26): build / packaging panel, data layer.
// Build profiles (platform target, Debug/Release
// configuration, product name, version, output
// directory, preprocessor defines) and the asset bake
// list (source -> output entries per bake kind, with
// compression level and size estimate) are validated
// field by field; every illegal value is refused by
// name with the entry id and the offending field,
// never clamped silently. Panel mutations are
// transactional: a refused add/update/remove leaves
// the document untouched. The bake manifest text and
// its digest are deterministic: entries are sorted by
// output path before hashing, so insertion order does
// not change the digest. Header-only; real-window
// panel rendering and real builds/packaging
// NOT_VERIFIED. Nothing here compiles, bakes, or
// writes files.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace wf::editor::build61 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealBuildVerified = false;
inline constexpr std::size_t kMaxProfiles = 64;
inline constexpr std::size_t kMaxBakeEntries = 8192;
inline constexpr std::size_t kMaxDefinesPerProfile = 128;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr std::size_t kMaxPathLength = 512;
inline constexpr std::uint32_t kMaxCompressionLevel = 9;
inline constexpr std::uint64_t kMaxEstimatedBytes =
    64ull * 1024ull * 1024ull * 1024ull;  // 64 GiB per entry

enum class PlatformTarget {
  WindowsX64,
  LinuxX64,
  MacOSArm64,
  MacOSX64,
  AndroidArm64,
  IOSArm64,
};

inline const char* platform_target_name(PlatformTarget target) {
  switch (target) {
    case PlatformTarget::WindowsX64: return "windows-x64";
    case PlatformTarget::LinuxX64: return "linux-x64";
    case PlatformTarget::MacOSArm64: return "macos-arm64";
    case PlatformTarget::MacOSX64: return "macos-x64";
    case PlatformTarget::AndroidArm64: return "android-arm64";
    case PlatformTarget::IOSArm64: return "ios-arm64";
  }
  return "?";
}

inline bool platform_is_mobile(PlatformTarget target) {
  return target == PlatformTarget::AndroidArm64 ||
         target == PlatformTarget::IOSArm64;
}

enum class BuildConfig { Debug, Release };

inline const char* build_config_name(BuildConfig config) {
  switch (config) {
    case BuildConfig::Debug: return "debug";
    case BuildConfig::Release: return "release";
  }
  return "?";
}

enum class BakeKind {
  Texture,
  Mesh,
  Audio,
  Shader,
  Scene,
  Animation,
  Font,
  Raw,
};

inline const char* bake_kind_name(BakeKind kind) {
  switch (kind) {
    case BakeKind::Texture: return "texture";
    case BakeKind::Mesh: return "mesh";
    case BakeKind::Audio: return "audio";
    case BakeKind::Shader: return "shader";
    case BakeKind::Scene: return "scene";
    case BakeKind::Animation: return "animation";
    case BakeKind::Font: return "font";
    case BakeKind::Raw: return "raw";
  }
  return "?";
}

struct BuildProfile {
  std::string id;
  PlatformTarget target = PlatformTarget::LinuxX64;
  BuildConfig config = BuildConfig::Debug;
  // Executable / bundle base name, no path separators.
  std::string product_name;
  // Dotted numeric version, exactly major.minor.patch.
  std::string version = "0.1.0";
  // Project-relative output directory.
  std::string output_dir = "build/out";
  // Preprocessor defines, NAME or NAME=value.
  std::vector<std::string> defines;
  // Development-only features (dev console, cheats).
  // Refused on Release profiles by name.
  bool development_build = false;
  bool include_debug_symbols = true;
  // Stripping symbols from a Debug profile defeats its
  // purpose; refused by name.
  bool strip_symbols = false;
  bool operator==(const BuildProfile& o) const {
    return id == o.id && target == o.target &&
           config == o.config &&
           product_name == o.product_name &&
           version == o.version && output_dir == o.output_dir &&
           defines == o.defines &&
           development_build == o.development_build &&
           include_debug_symbols == o.include_debug_symbols &&
           strip_symbols == o.strip_symbols;
  }
};

struct BakeEntry {
  std::string id;
  BakeKind kind = BakeKind::Raw;
  // Project-relative source and cooked output paths.
  std::string source_path;
  std::string output_path;
  std::uint32_t compression_level = 6;  // 0..9
  std::uint64_t estimated_bytes = 0;
  bool enabled = true;
  bool operator==(const BakeEntry& o) const {
    return id == o.id && kind == o.kind &&
           source_path == o.source_path &&
           output_path == o.output_path &&
           compression_level == o.compression_level &&
           estimated_bytes == o.estimated_bytes &&
           enabled == o.enabled;
  }
};

struct BuildPanel {
  std::vector<BuildProfile> profiles;
  std::vector<BakeEntry> bake_entries;
  // Empty means no profile selected yet.
  std::string active_profile_id;
  const BuildProfile* find_profile(const std::string& id) const {
    for (const BuildProfile& profile : profiles)
      if (profile.id == id) return &profile;
    return nullptr;
  }
  const BakeEntry* find_bake_entry(const std::string& id) const {
    for (const BakeEntry& entry : bake_entries)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  bool operator==(const BuildPanel& o) const {
    return profiles == o.profiles &&
           bake_entries == o.bake_entries &&
           active_profile_id == o.active_profile_id;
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
// Project-relative path: forward slashes, no leading
// slash or drive, no "." or ".." segments, no empty
// segments, no backslashes, no trailing slash.
inline bool valid_relative_path(const std::string& path) {
  if (path.empty() || path.size() > kMaxPathLength)
    return false;
  if (path.front() == '/' || path.back() == '/') return false;
  if (path.size() >= 2 && path[1] == ':') return false;
  std::size_t begin = 0;
  while (begin <= path.size()) {
    const std::size_t slash = path.find('/', begin);
    const std::size_t end = slash == std::string::npos
                                ? path.size()
                                : slash;
    const std::string segment =
        path.substr(begin, end - begin);
    if (segment.empty() || segment == "." || segment == "..")
      return false;
    for (char c : segment) {
      const bool ok = (c >= 'a' && c <= 'z') ||
                      (c >= 'A' && c <= 'Z') ||
                      (c >= '0' && c <= '9') || c == '_' ||
                      c == '-' || c == '.';
      if (!ok) return false;
    }
    if (slash == std::string::npos) break;
    begin = slash + 1;
  }
  return true;
}
inline bool valid_version(const std::string& version) {
  int parts = 0;
  std::size_t begin = 0;
  while (begin <= version.size()) {
    const std::size_t dot = version.find('.', begin);
    const std::size_t end =
        dot == std::string::npos ? version.size() : dot;
    if (end == begin || end - begin > 6) return false;
    for (std::size_t i = begin; i < end; ++i)
      if (version[i] < '0' || version[i] > '9') return false;
    // No leading zeros unless the part is exactly "0".
    if (end - begin > 1 && version[begin] == '0') return false;
    ++parts;
    if (dot == std::string::npos) break;
    begin = dot + 1;
  }
  return parts == 3;
}
inline bool valid_define_name(const std::string& name) {
  if (name.empty() || name.size() > kMaxIdLength) return false;
  const char first = name.front();
  if (!((first >= 'a' && first <= 'z') ||
        (first >= 'A' && first <= 'Z') || first == '_'))
    return false;
  for (char c : name) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_';
    if (!ok) return false;
  }
  return true;
}
inline std::string define_name_of(const std::string& define) {
  const std::size_t eq = define.find('=');
  return eq == std::string::npos ? define
                                 : define.substr(0, eq);
}
inline std::uint64_t fnv1a64(const std::string& text) {
  std::uint64_t hash = 1469598103934665603ull;
  for (unsigned char c : text) {
    hash ^= c;
    hash *= 1099511628211ull;
  }
  return hash;
}
inline std::string hex64(std::uint64_t value) {
  char buf[17];
  std::snprintf(buf, sizeof(buf), "%016llx",
                static_cast<unsigned long long>(value));
  return buf;
}
}  // namespace detail

inline std::string validate_profile(const BuildProfile& profile) {
  if (!detail::valid_id(profile.id))
    return "BuildProfileIdInvalid:id=" + profile.id;
  const std::string where = "id=" + profile.id;
  if (!detail::valid_id(profile.product_name))
    return "BuildProductNameInvalid:" + where +
           ":product_name=" + profile.product_name;
  if (!detail::valid_version(profile.version))
    return "BuildVersionInvalid:" + where +
           ":version=" + profile.version +
           ":expected=major.minor.patch";
  if (!detail::valid_relative_path(profile.output_dir))
    return "BuildOutputDirInvalid:" + where +
           ":output_dir=" + profile.output_dir;
  if (profile.defines.size() > kMaxDefinesPerProfile)
    return "BuildDefineCountInvalid:" + where + ":count=" +
           std::to_string(profile.defines.size()) + ":max=" +
           std::to_string(kMaxDefinesPerProfile);
  for (std::size_t i = 0; i < profile.defines.size(); ++i) {
    const std::string& define = profile.defines[i];
    const std::string name = detail::define_name_of(define);
    const std::size_t eq = define.find('=');
    const bool value_ok =
        eq == std::string::npos || eq + 1 < define.size();
    if (!detail::valid_define_name(name) || !value_ok)
      return "BuildDefineInvalid:" + where +
             ":define=" + define;
    for (std::size_t j = i + 1; j < profile.defines.size();
         ++j)
      if (detail::define_name_of(profile.defines[j]) == name)
        return "BuildDefineDuplicate:" + where +
               ":define=" + name;
  }
  if (profile.config == BuildConfig::Release &&
      profile.development_build)
    return "BuildDevelopmentInRelease:" + where;
  if (profile.config == BuildConfig::Debug &&
      profile.strip_symbols)
    return "BuildStripSymbolsInDebug:" + where;
  return "";
}

inline std::string validate_bake_entry(const BakeEntry& entry) {
  if (!detail::valid_id(entry.id))
    return "BuildBakeIdInvalid:id=" + entry.id;
  const std::string where = "id=" + entry.id;
  if (!detail::valid_relative_path(entry.source_path))
    return "BuildBakeSourcePathInvalid:" + where +
           ":source_path=" + entry.source_path;
  if (!detail::valid_relative_path(entry.output_path))
    return "BuildBakeOutputPathInvalid:" + where +
           ":output_path=" + entry.output_path;
  if (entry.source_path == entry.output_path)
    return "BuildBakePathSame:" + where +
           ":path=" + entry.source_path;
  // Cooked output must carry an extension so the runtime
  // loader can dispatch on it.
  const std::size_t slash = entry.output_path.rfind('/');
  const std::size_t dot = entry.output_path.rfind('.');
  if (dot == std::string::npos ||
      (slash != std::string::npos && dot < slash) ||
      dot + 1 >= entry.output_path.size())
    return "BuildBakeOutputExtensionMissing:" + where +
           ":output_path=" + entry.output_path;
  if (entry.compression_level > kMaxCompressionLevel)
    return "BuildBakeCompressionOutOfRange:" + where +
           ":compression_level=" +
           std::to_string(entry.compression_level) +
           ":range=0.." + std::to_string(kMaxCompressionLevel);
  if (entry.estimated_bytes > kMaxEstimatedBytes)
    return "BuildBakeSizeOutOfRange:" + where +
           ":estimated_bytes=" +
           std::to_string(entry.estimated_bytes) + ":max=" +
           std::to_string(kMaxEstimatedBytes);
  return "";
}

// Whole-panel validation: caps, every entry, duplicate
// ids, duplicate bake outputs (two entries cooking to
// the same file), and the active profile reference.
inline std::string validate_panel(const BuildPanel& panel) {
  if (panel.profiles.size() > kMaxProfiles)
    return "BuildProfileCountInvalid:count=" +
           std::to_string(panel.profiles.size()) + ":max=" +
           std::to_string(kMaxProfiles);
  if (panel.bake_entries.size() > kMaxBakeEntries)
    return "BuildBakeCountInvalid:count=" +
           std::to_string(panel.bake_entries.size()) +
           ":max=" + std::to_string(kMaxBakeEntries);
  for (std::size_t i = 0; i < panel.profiles.size(); ++i) {
    const std::string err = validate_profile(panel.profiles[i]);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.profiles.size(); ++j)
      if (panel.profiles[j].id == panel.profiles[i].id)
        return "BuildProfileIdDuplicate:id=" +
               panel.profiles[i].id;
  }
  for (std::size_t i = 0; i < panel.bake_entries.size(); ++i) {
    const BakeEntry& entry = panel.bake_entries[i];
    const std::string err = validate_bake_entry(entry);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.bake_entries.size();
         ++j) {
      if (panel.bake_entries[j].id == entry.id)
        return "BuildBakeIdDuplicate:id=" + entry.id;
      if (panel.bake_entries[j].output_path ==
          entry.output_path)
        return "BuildBakeOutputDuplicate:output_path=" +
               entry.output_path + ":entries=" + entry.id +
               "," + panel.bake_entries[j].id;
    }
  }
  if (!panel.active_profile_id.empty() &&
      panel.find_profile(panel.active_profile_id) == nullptr)
    return "BuildActiveProfileDangling:active_profile_id=" +
           panel.active_profile_id;
  return "";
}

// Transactional mutations: validate the would-be panel
// first; on refusal the document is left untouched.
inline std::string add_profile(BuildPanel* panel,
                               const BuildProfile& profile) {
  BuildPanel next = *panel;
  next.profiles.push_back(profile);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_bake_entry(BuildPanel* panel,
                                  const BakeEntry& entry) {
  BuildPanel next = *panel;
  next.bake_entries.push_back(entry);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_profile(BuildPanel* panel,
                                  const BuildProfile& profile) {
  BuildPanel next = *panel;
  bool found = false;
  for (BuildProfile& entry : next.profiles)
    if (entry.id == profile.id) {
      entry = profile;
      found = true;
    }
  if (!found)
    return "BuildProfileUnknown:id=" + profile.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_bake_entry(BuildPanel* panel,
                                     const BakeEntry& entry) {
  BuildPanel next = *panel;
  bool found = false;
  for (BakeEntry& existing : next.bake_entries)
    if (existing.id == entry.id) {
      existing = entry;
      found = true;
    }
  if (!found) return "BuildBakeUnknown:id=" + entry.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
// Removing the active profile is refused by name;
// select another profile (or none) first.
inline std::string remove_profile(BuildPanel* panel,
                                  const std::string& id) {
  if (panel->find_profile(id) == nullptr)
    return "BuildProfileUnknown:id=" + id;
  if (panel->active_profile_id == id)
    return "BuildProfileActive:id=" + id;
  BuildPanel next = *panel;
  std::vector<BuildProfile> kept;
  for (const BuildProfile& profile : next.profiles)
    if (profile.id != id) kept.push_back(profile);
  next.profiles = kept;
  *panel = next;
  return "";
}
inline std::string remove_bake_entry(BuildPanel* panel,
                                     const std::string& id) {
  if (panel->find_bake_entry(id) == nullptr)
    return "BuildBakeUnknown:id=" + id;
  BuildPanel next = *panel;
  std::vector<BakeEntry> kept;
  for (const BakeEntry& entry : next.bake_entries)
    if (entry.id != id) kept.push_back(entry);
  next.bake_entries = kept;
  *panel = next;
  return "";
}
// Empty id clears the selection.
inline std::string set_active_profile(BuildPanel* panel,
                                      const std::string& id) {
  if (!id.empty() && panel->find_profile(id) == nullptr)
    return "BuildProfileUnknown:id=" + id;
  panel->active_profile_id = id;
  return "";
}

inline std::size_t enabled_bake_count(const BuildPanel& panel) {
  std::size_t count = 0;
  for (const BakeEntry& entry : panel.bake_entries)
    if (entry.enabled) ++count;
  return count;
}

inline std::uint64_t total_estimated_bytes(
    const BuildPanel& panel) {
  std::uint64_t total = 0;
  for (const BakeEntry& entry : panel.bake_entries)
    if (entry.enabled) total += entry.estimated_bytes;
  return total;
}

struct ManifestResult {
  std::string error;
  std::string text;
  // FNV-1a 64 over the manifest text, 16 hex digits.
  // Integrity/diff aid only, not a signature.
  std::string digest;
  bool ok() const { return error.empty(); }
};

// Deterministic bake manifest for the active profile:
// header lines for the profile, then one line per
// enabled bake entry sorted by output path. Refused
// by name when the panel is invalid or no profile is
// active; disabled entries are excluded.
inline ManifestResult bake_manifest(const BuildPanel& panel) {
  ManifestResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  const BuildProfile* profile =
      panel.find_profile(panel.active_profile_id);
  if (profile == nullptr) {
    result.error = "BuildNoActiveProfile";
    return result;
  }
  std::vector<const BakeEntry*> enabled;
  for (const BakeEntry& entry : panel.bake_entries)
    if (entry.enabled) enabled.push_back(&entry);
  std::sort(enabled.begin(), enabled.end(),
            [](const BakeEntry* a, const BakeEntry* b) {
              return a->output_path < b->output_path;
            });
  std::string text = "shuttleforge-bake-manifest\nversion=1\n";
  text += "profile=" + profile->id +
          " target=" + platform_target_name(profile->target) +
          " config=" + build_config_name(profile->config) +
          " product=" + profile->product_name +
          " product_version=" + profile->version +
          " output_dir=" + profile->output_dir + "\n";
  std::vector<std::string> defines = profile->defines;
  std::sort(defines.begin(), defines.end());
  for (const std::string& define : defines)
    text += "define " + define + "\n";
  for (const BakeEntry* entry : enabled)
    text += "bake " + entry->output_path +
            " kind=" + bake_kind_name(entry->kind) +
            " source=" + entry->source_path +
            " compression=" +
            std::to_string(entry->compression_level) +
            " estimated_bytes=" +
            std::to_string(entry->estimated_bytes) + "\n";
  text += "entries=" + std::to_string(enabled.size()) +
          " total_estimated_bytes=" +
          std::to_string(total_estimated_bytes(panel)) + "\n";
  text += "end\n";
  result.text = text;
  result.digest = detail::hex64(detail::fnv1a64(text));
  return result;
}

struct BuildPlan {
  std::string error;
  // Ordered step names a real builder would run. This
  // layer only plans; it executes nothing.
  std::vector<std::string> steps;
  std::string manifest_digest;
  bool ok() const { return error.empty(); }
};

// Readiness gate + ordered plan for the active
// profile. Refused by name when the panel is invalid,
// no profile is active, or no bake entry is enabled.
inline BuildPlan build_plan(const BuildPanel& panel) {
  BuildPlan plan;
  const ManifestResult manifest = bake_manifest(panel);
  if (!manifest.ok()) {
    plan.error = manifest.error;
    return plan;
  }
  if (enabled_bake_count(panel) == 0) {
    plan.error = "BuildNoEnabledBakeEntries:active_profile_id=" +
                 panel.active_profile_id;
    return plan;
  }
  const BuildProfile* profile =
      panel.find_profile(panel.active_profile_id);
  plan.manifest_digest = manifest.digest;
  plan.steps = {"validate",
                std::string("bake:") +
                    std::to_string(enabled_bake_count(panel)),
                std::string("compile:") +
                    platform_target_name(profile->target) + ":" +
                    build_config_name(profile->config),
                "link:" + profile->product_name,
                "package:" + profile->output_dir};
  if (profile->strip_symbols)
    plan.steps.insert(plan.steps.end() - 1, "strip-symbols");
  return plan;
}

inline std::string describe_panel(const BuildPanel& panel) {
  return "BuildPanel profiles=" +
         std::to_string(panel.profiles.size()) +
         " bake_entries=" +
         std::to_string(panel.bake_entries.size()) +
         " enabled=" + std::to_string(enabled_bake_count(panel)) +
         " active=" +
         (panel.active_profile_id.empty()
              ? std::string("none")
              : panel.active_profile_id) +
         " real_window=NOT_VERIFIED"
         " real_build=NOT_VERIFIED";
}

}  // namespace wf::editor::build61
