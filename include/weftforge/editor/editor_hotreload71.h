#pragma once

// Shuttleforge editor step 21 (seventy-first cut,
// 2026-12-26): hot-update panel, data layer. A
// package is authored as current -> target semver on
// a channel, a sorted delta manifest (add / modify /
// delete entries with sizes and checksums), a
// rollback point pinned to the current version, an
// apply window with an explicit restart flag, and a
// signature reference. Cross-field contradictions
// are refused by name: target not ahead of current,
// prerelease on the stable channel, code packages
// that claim no restart, immediate apply of a major
// bump, a manifest checksum that does not match the
// deltas, and a missing signature (no algorithm, no
// key id or no signature reference). Edits are
// transactional: a refused edit leaves the panel
// untouched. Serialisation is deterministic (fixed
// field order, deltas sorted by path) and
// deserialise is strict and transactional.
//
// Caliber, in plain fields: applied=false
// everywhere. Nothing here downloads, patches files
// or restarts anything; apply_update and
// rollback_now are refused by name. The signature is
// a reference only, never key material. Header-only;
// real-window panel rendering, real download and
// real hot update NOT_VERIFIED.

#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace wf::editor::hotreload71 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealDownloadVerified = false;
inline constexpr bool kRealHotUpdateVerified = false;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr std::size_t kMaxPathLength = 256;
inline constexpr std::size_t kMaxDeltaEntries = 1024;
inline constexpr std::uint64_t kMaxPackageBytes =
    2ull * 1024 * 1024 * 1024;

struct SemVer {
  int major = 0;
  int minor = 0;
  int patch = 0;
  // Empty for a release; otherwise dot-separated
  // [a-z0-9-] identifiers, e.g. "beta.2".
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

// -1 / 0 / 1. A prerelease sorts before its release.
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

// Strict semver: three numeric components without
// leading zeros, optional -prerelease, no build
// metadata in this layer.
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

enum class Channel { Stable, Beta, Nightly };
enum class PackageKind { Content, Code, Mixed };
enum class ApplyWindow {
  Immediate,
  OnEditorIdle,
  OnRestart,
  Manual
};
enum class DeltaAction { Add, Modify, Delete };

inline const char* channel_name(Channel channel) {
  switch (channel) {
    case Channel::Stable: return "stable";
    case Channel::Beta: return "beta";
    case Channel::Nightly: return "nightly";
  }
  return "unknown";
}
inline const char* package_kind_name(PackageKind kind) {
  switch (kind) {
    case PackageKind::Content: return "content";
    case PackageKind::Code: return "code";
    case PackageKind::Mixed: return "mixed";
  }
  return "unknown";
}
inline const char* apply_window_name(ApplyWindow window) {
  switch (window) {
    case ApplyWindow::Immediate: return "immediate";
    case ApplyWindow::OnEditorIdle: return "on_editor_idle";
    case ApplyWindow::OnRestart: return "on_restart";
    case ApplyWindow::Manual: return "manual";
  }
  return "unknown";
}
inline const char* delta_action_name(DeltaAction action) {
  switch (action) {
    case DeltaAction::Add: return "add";
    case DeltaAction::Modify: return "modify";
    case DeltaAction::Delete: return "delete";
  }
  return "unknown";
}

struct DeltaEntry {
  // Relative package path, forward slashes only.
  std::string path;
  DeltaAction action = DeltaAction::Modify;
  // Add / modify: payload size and its checksum.
  // Delete: both exactly 0.
  std::uint64_t size_bytes = 0;
  std::uint64_t checksum = 0;
  bool operator==(const DeltaEntry& o) const {
    return path == o.path && action == o.action &&
           size_bytes == o.size_bytes && checksum == o.checksum;
  }
};

struct RollbackPoint {
  std::string point_id;
  // Pinned to the version being updated away from.
  SemVer from_version;
  std::uint64_t snapshot_bytes = 0;
  int retain_days = 14;
  bool operator==(const RollbackPoint& o) const {
    return point_id == o.point_id &&
           from_version == o.from_version &&
           snapshot_bytes == o.snapshot_bytes &&
           retain_days == o.retain_days;
  }
};

// Signature reference only: algorithm, which key
// signed, and where the signature lives. No key
// material and no signature bytes in this layer.
struct SignatureSpec {
  std::string algorithm;       // "ed25519" / "ecdsa_p256"
  std::string key_id;
  std::string signature_ref;
  bool operator==(const SignatureSpec& o) const {
    return algorithm == o.algorithm && key_id == o.key_id &&
           signature_ref == o.signature_ref;
  }
};

struct HotReloadPanel {
  SemVer current_version{1, 4, 2, ""};
  SemVer target_version{1, 5, 0, ""};
  Channel channel = Channel::Stable;
  PackageKind kind = PackageKind::Content;
  // Sorted by path, unique.
  std::vector<DeltaEntry> deltas;
  // FNV-1a 64 over the canonical delta lines; see
  // compute_manifest_checksum.
  std::uint64_t manifest_checksum = 0;
  RollbackPoint rollback;
  ApplyWindow window = ApplyWindow::OnEditorIdle;
  bool requires_restart = false;
  SignatureSpec signature;
  // Plain caliber: authoring data only, never
  // applied to a running editor by this layer.
  bool applied = false;
  bool operator==(const HotReloadPanel& o) const {
    return current_version == o.current_version &&
           target_version == o.target_version &&
           channel == o.channel && kind == o.kind &&
           deltas == o.deltas &&
           manifest_checksum == o.manifest_checksum &&
           rollback == o.rollback && window == o.window &&
           requires_restart == o.requires_restart &&
           signature == o.signature && applied == o.applied;
  }
};

inline std::uint64_t compute_manifest_checksum(
    const std::vector<DeltaEntry>& deltas) {
  std::uint64_t hash = 14695981039346656037ull;
  const auto mix = [&hash](const std::string& text) {
    for (unsigned char c : text) {
      hash ^= c;
      hash *= 1099511628211ull;
    }
  };
  for (const DeltaEntry& entry : deltas) {
    mix(entry.path);
    mix("|");
    mix(delta_action_name(entry.action));
    mix("|");
    mix(std::to_string(entry.size_bytes));
    mix("|");
    mix(std::to_string(entry.checksum));
    mix("\n");
  }
  return hash;
}

inline HotReloadPanel default_panel() {
  HotReloadPanel panel;
  DeltaEntry textures;
  textures.path = "content/textures/terrain_atlas.bin";
  textures.action = DeltaAction::Modify;
  textures.size_bytes = 8388608;
  textures.checksum = 0x9e3779b97f4a7c15ull;
  DeltaEntry level;
  level.path = "content/levels/harbor_intro.wflevel";
  level.action = DeltaAction::Add;
  level.size_bytes = 1048576;
  level.checksum = 0xc2b2ae3d27d4eb4full;
  panel.deltas.push_back(level);
  DeltaEntry stale;
  stale.path = "content/levels/old_tutorial.wflevel";
  stale.action = DeltaAction::Delete;
  panel.deltas.push_back(stale);
  panel.deltas.push_back(textures);
  panel.manifest_checksum =
      compute_manifest_checksum(panel.deltas);
  panel.rollback.point_id = "pre_1_5_0";
  panel.rollback.from_version = panel.current_version;
  panel.rollback.snapshot_bytes = 67108864;
  panel.rollback.retain_days = 14;
  panel.signature.algorithm = "ed25519";
  panel.signature.key_id = "release_signing_1";
  panel.signature.signature_ref = "sigref_1_5_0_stable";
  return panel;
}

namespace detail {
inline bool valid_id(const std::string& id) {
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
// Relative package path: no leading slash, no drive
// colon, no backslash, no "." or ".." segment, no
// empty segment.
inline bool valid_package_path(const std::string& path) {
  if (path.empty() || path.size() > kMaxPathLength) return false;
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
inline std::string hex64(std::uint64_t value) {
  char buf[17];
  std::snprintf(buf, sizeof(buf), "%016llx",
                static_cast<unsigned long long>(value));
  return buf;
}
}  // namespace detail

inline std::string validate_version(const char* where,
                                    const SemVer& version) {
  if (version.major < 0 || version.minor < 0 || version.patch < 0)
    return std::string("HotReloadVersionNegative:") + where +
           ":version=" + semver_text(version);
  if (!version.prerelease.empty() &&
      !detail::valid_prerelease(version.prerelease))
    return std::string("HotReloadPrereleaseInvalid:") + where +
           ":version=" + semver_text(version);
  if (version.major == 0 && version.minor == 0 &&
      version.patch == 0)
    return std::string("HotReloadVersionZero:") + where +
           ":version=0.0.0";
  return "";
}

inline std::string validate_delta(const DeltaEntry& entry) {
  if (!detail::valid_package_path(entry.path))
    return "HotReloadDeltaPathInvalid:path=" + entry.path;
  if (entry.action == DeltaAction::Delete) {
    if (entry.size_bytes != 0 || entry.checksum != 0)
      return "HotReloadDeleteDeltaCarriesPayload:path=" +
             entry.path +
             ":size_bytes=" + std::to_string(entry.size_bytes) +
             ":checksum=" + detail::hex64(entry.checksum);
    return "";
  }
  if (entry.size_bytes == 0)
    return "HotReloadDeltaEmptyPayload:path=" + entry.path +
           ":action=" + delta_action_name(entry.action);
  if (entry.checksum == 0)
    return "HotReloadDeltaChecksumMissing:path=" + entry.path +
           ":action=" + delta_action_name(entry.action);
  return "";
}

inline std::string validate_signature(
    const SignatureSpec& signature) {
  // A missing signature is refused by name, field by
  // field: an unsigned package is never authored
  // into a panel that looks ready.
  if (signature.algorithm.empty())
    return "HotReloadSignatureMissing:field=algorithm"
           ":applied=false";
  if (signature.algorithm != "ed25519" &&
      signature.algorithm != "ecdsa_p256")
    return "HotReloadSignatureAlgorithmUnsupported:algorithm=" +
           signature.algorithm + ":supported=ed25519,ecdsa_p256";
  if (signature.key_id.empty())
    return "HotReloadSignatureMissing:field=key_id"
           ":applied=false";
  if (!detail::valid_id(signature.key_id))
    return "HotReloadSignatureKeyIdInvalid:key_id=" +
           signature.key_id;
  if (signature.signature_ref.empty())
    return "HotReloadSignatureMissing:field=signature_ref"
           ":applied=false";
  if (!detail::valid_id(signature.signature_ref))
    return "HotReloadSignatureRefInvalid:signature_ref=" +
           signature.signature_ref;
  return "";
}

inline std::uint64_t total_delta_bytes(
    const HotReloadPanel& panel) {
  std::uint64_t total = 0;
  for (const DeltaEntry& entry : panel.deltas)
    total += entry.size_bytes;
  return total;
}

inline std::string validate_panel(const HotReloadPanel& panel) {
  if (panel.applied)
    return "HotReloadAppliedInDataLayer:applied=true"
           ":expected=false";
  std::string err =
      validate_version("current_version", panel.current_version);
  if (!err.empty()) return err;
  err = validate_version("target_version", panel.target_version);
  if (!err.empty()) return err;
  if (semver_compare(panel.target_version,
                     panel.current_version) <= 0)
    return "HotReloadTargetNotAhead:current=" +
           semver_text(panel.current_version) +
           ":target=" + semver_text(panel.target_version);
  if (panel.channel == Channel::Stable &&
      !panel.target_version.prerelease.empty())
    return "HotReloadPrereleaseOnStableChannel:target=" +
           semver_text(panel.target_version);
  if (panel.channel != Channel::Stable &&
      panel.target_version.prerelease.empty())
    return "HotReloadReleaseOnPrereleaseChannel:channel=" +
           std::string(channel_name(panel.channel)) +
           ":target=" + semver_text(panel.target_version);
  const bool major_bump =
      panel.target_version.major > panel.current_version.major;
  if (panel.kind != PackageKind::Content &&
      !panel.requires_restart)
    return "HotReloadCodePackageWithoutRestart:kind=" +
           std::string(package_kind_name(panel.kind)) +
           ":requires_restart=false";
  if (major_bump && !panel.requires_restart)
    return "HotReloadMajorBumpWithoutRestart:current=" +
           semver_text(panel.current_version) +
           ":target=" + semver_text(panel.target_version);
  if (panel.window == ApplyWindow::Immediate &&
      (panel.requires_restart ||
       panel.kind != PackageKind::Content || major_bump))
    return "HotReloadImmediateWindowUnsafe:kind=" +
           std::string(package_kind_name(panel.kind)) +
           ":requires_restart=" +
           std::string(panel.requires_restart ? "true" : "false") +
           ":major_bump=" + (major_bump ? "true" : "false");
  if (panel.window == ApplyWindow::OnRestart &&
      !panel.requires_restart)
    return "HotReloadRestartWindowWithoutRestartFlag"
           ":window=on_restart:requires_restart=false";
  if (panel.deltas.empty())
    return "HotReloadEmptyManifest:count=0";
  if (panel.deltas.size() > kMaxDeltaEntries)
    return "HotReloadDeltaCountOverLimit:count=" +
           std::to_string(panel.deltas.size()) +
           ":max=" + std::to_string(kMaxDeltaEntries);
  for (std::size_t i = 0; i < panel.deltas.size(); ++i) {
    err = validate_delta(panel.deltas[i]);
    if (!err.empty()) return err;
    if (i > 0 && panel.deltas[i - 1].path >= panel.deltas[i].path)
      return "HotReloadDeltasNotSortedUnique:path=" +
             panel.deltas[i].path;
  }
  if (total_delta_bytes(panel) > kMaxPackageBytes)
    return "HotReloadPackageTooLarge:total_bytes=" +
           std::to_string(total_delta_bytes(panel)) +
           ":max=" + std::to_string(kMaxPackageBytes);
  const std::uint64_t expected =
      compute_manifest_checksum(panel.deltas);
  if (panel.manifest_checksum != expected)
    return "HotReloadManifestChecksumMismatch:manifest=" +
           detail::hex64(panel.manifest_checksum) +
           ":computed=" + detail::hex64(expected);
  if (!detail::valid_id(panel.rollback.point_id))
    return "HotReloadRollbackPointIdInvalid:point_id=" +
           panel.rollback.point_id;
  if (!(panel.rollback.from_version == panel.current_version))
    return "HotReloadRollbackVersionMismatch:from=" +
           semver_text(panel.rollback.from_version) +
           ":current=" + semver_text(panel.current_version);
  if (panel.rollback.snapshot_bytes == 0)
    return "HotReloadRollbackSnapshotEmpty:point_id=" +
           panel.rollback.point_id;
  if (panel.rollback.retain_days < 1 ||
      panel.rollback.retain_days > 90)
    return "HotReloadRollbackRetainOutOfRange:retain_days=" +
           std::to_string(panel.rollback.retain_days) +
           ":range=1..90";
  return validate_signature(panel.signature);
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string set_versions(HotReloadPanel* panel,
                                const SemVer& current,
                                const SemVer& target,
                                Channel channel) {
  HotReloadPanel next = *panel;
  next.current_version = current;
  next.target_version = target;
  next.channel = channel;
  // Keep the rollback pin honest when the current
  // version moves: it always pins where we are.
  next.rollback.from_version = current;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_apply_policy(HotReloadPanel* panel,
                                    PackageKind kind,
                                    ApplyWindow window,
                                    bool requires_restart) {
  HotReloadPanel next = *panel;
  next.kind = kind;
  next.window = window;
  next.requires_restart = requires_restart;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
// Replacing the manifest recomputes its checksum, so
// an authored manifest is never left mismatched;
// tampering afterwards is caught by validate_panel.
inline std::string set_deltas(
    HotReloadPanel* panel,
    const std::vector<DeltaEntry>& deltas) {
  HotReloadPanel next = *panel;
  next.deltas = deltas;
  next.manifest_checksum = compute_manifest_checksum(deltas);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_delta(HotReloadPanel* panel,
                             const DeltaEntry& entry) {
  for (const DeltaEntry& existing : panel->deltas)
    if (existing.path == entry.path)
      return "HotReloadDeltaPathDuplicate:path=" + entry.path;
  std::vector<DeltaEntry> deltas = panel->deltas;
  std::size_t at = 0;
  while (at < deltas.size() && deltas[at].path < entry.path) ++at;
  deltas.insert(deltas.begin() + static_cast<std::ptrdiff_t>(at),
                entry);
  return set_deltas(panel, deltas);
}
inline std::string remove_delta(HotReloadPanel* panel,
                                const std::string& path) {
  std::vector<DeltaEntry> kept;
  bool found = false;
  for (const DeltaEntry& entry : panel->deltas) {
    if (entry.path == path) found = true;
    else kept.push_back(entry);
  }
  if (!found) return "HotReloadDeltaNotFound:path=" + path;
  return set_deltas(panel, kept);
}
inline std::string set_rollback(HotReloadPanel* panel,
                                const RollbackPoint& rollback) {
  HotReloadPanel next = *panel;
  next.rollback = rollback;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_signature(HotReloadPanel* panel,
                                 const SignatureSpec& signature) {
  HotReloadPanel next = *panel;
  next.signature = signature;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

struct HotReloadReport {
  std::string error;
  std::string current_version;
  std::string target_version;
  std::size_t add_count = 0;
  std::size_t modify_count = 0;
  std::size_t delete_count = 0;
  std::uint64_t total_bytes = 0;
  bool requires_restart = false;
  bool signature_present = false;
  // Report only: nothing is applied.
  bool applied = false;
  bool ok() const { return error.empty(); }
};

inline HotReloadReport report_hotreload(
    const HotReloadPanel& panel) {
  HotReloadReport report;
  report.error = validate_panel(panel);
  if (!report.error.empty()) return report;
  report.current_version = semver_text(panel.current_version);
  report.target_version = semver_text(panel.target_version);
  for (const DeltaEntry& entry : panel.deltas) {
    if (entry.action == DeltaAction::Add) ++report.add_count;
    else if (entry.action == DeltaAction::Modify)
      ++report.modify_count;
    else ++report.delete_count;
  }
  report.total_bytes = total_delta_bytes(panel);
  report.requires_restart = panel.requires_restart;
  report.signature_present =
      validate_signature(panel.signature).empty();
  return report;
}

// Applying or rolling back is outside the data layer
// and is refused by name, signature or not.
inline std::string apply_update(const HotReloadPanel& panel) {
  const std::string err = validate_panel(panel);
  if (!err.empty()) return err;
  return "HotReloadApplyRefused:current=" +
         semver_text(panel.current_version) +
         ":target=" + semver_text(panel.target_version) +
         ":window=" + apply_window_name(panel.window) +
         ":requires_restart=" +
         std::string(panel.requires_restart ? "true" : "false") +
         ":applied=false:real_hot_update=NOT_VERIFIED";
}
inline std::string rollback_now(const HotReloadPanel& panel) {
  const std::string err = validate_panel(panel);
  if (!err.empty()) return err;
  return "HotReloadRollbackRefused:point_id=" +
         panel.rollback.point_id +
         ":from=" + semver_text(panel.rollback.from_version) +
         ":applied=false:real_hot_update=NOT_VERIFIED";
}

inline std::string describe_panel(const HotReloadPanel& panel) {
  const HotReloadReport report = report_hotreload(panel);
  return "HotReloadPanel current=" + report.current_version +
         " target=" + report.target_version +
         " channel=" + channel_name(panel.channel) +
         " kind=" + package_kind_name(panel.kind) +
         " deltas=" + std::to_string(panel.deltas.size()) +
         " total_bytes=" + std::to_string(report.total_bytes) +
         " window=" + apply_window_name(panel.window) +
         " requires_restart=" +
         std::string(panel.requires_restart ? "true" : "false") +
         " rollback=" + panel.rollback.point_id +
         " applied=false"
         " real_window=NOT_VERIFIED"
         " real_download=NOT_VERIFIED"
         " real_hot_update=NOT_VERIFIED";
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
inline bool parse_hex64(const std::string& text,
                        std::uint64_t* value) {
  if (text.size() != 16) return false;
  std::uint64_t result = 0;
  for (char c : text) {
    int digit = -1;
    if (c >= '0' && c <= '9') digit = c - '0';
    else if (c >= 'a' && c <= 'f') digit = c - 'a' + 10;
    if (digit < 0) return false;
    result = result * 16 + static_cast<std::uint64_t>(digit);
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
inline bool channel_from(const std::string& name, Channel* out) {
  if (name == "stable") *out = Channel::Stable;
  else if (name == "beta") *out = Channel::Beta;
  else if (name == "nightly") *out = Channel::Nightly;
  else return false;
  return true;
}
inline bool kind_from(const std::string& name, PackageKind* out) {
  if (name == "content") *out = PackageKind::Content;
  else if (name == "code") *out = PackageKind::Code;
  else if (name == "mixed") *out = PackageKind::Mixed;
  else return false;
  return true;
}
inline bool window_from(const std::string& name,
                        ApplyWindow* out) {
  if (name == "immediate") *out = ApplyWindow::Immediate;
  else if (name == "on_editor_idle")
    *out = ApplyWindow::OnEditorIdle;
  else if (name == "on_restart") *out = ApplyWindow::OnRestart;
  else if (name == "manual") *out = ApplyWindow::Manual;
  else return false;
  return true;
}
inline bool action_from(const std::string& name,
                        DeltaAction* out) {
  if (name == "add") *out = DeltaAction::Add;
  else if (name == "modify") *out = DeltaAction::Modify;
  else if (name == "delete") *out = DeltaAction::Delete;
  else return false;
  return true;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool applied = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_panel(
    const HotReloadPanel& panel) {
  SerializeResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  std::string& out = result.text;
  out += "hotreload71-panel v1\n";
  out += "applied=false\n";
  out += "versions current=" + semver_text(panel.current_version) +
         " target=" + semver_text(panel.target_version) +
         " channel=" + channel_name(panel.channel) +
         " kind=" + package_kind_name(panel.kind) +
         " window=" + apply_window_name(panel.window) +
         " requires_restart=" +
         std::string(detail::bool_text(panel.requires_restart)) +
         "\n";
  out += "manifest count=" + std::to_string(panel.deltas.size()) +
         " checksum=" + detail::hex64(panel.manifest_checksum) +
         "\n";
  for (const DeltaEntry& entry : panel.deltas)
    out += "delta path=" + detail::escape(entry.path) +
           " action=" + delta_action_name(entry.action) +
           " size_bytes=" + std::to_string(entry.size_bytes) +
           " checksum=" + detail::hex64(entry.checksum) + "\n";
  out += "rollback point_id=" +
         detail::escape(panel.rollback.point_id) +
         " from=" + semver_text(panel.rollback.from_version) +
         " snapshot_bytes=" +
         std::to_string(panel.rollback.snapshot_bytes) +
         " retain_days=" +
         std::to_string(panel.rollback.retain_days) + "\n";
  out += "signature algorithm=" +
         detail::escape(panel.signature.algorithm) +
         " key_id=" + detail::escape(panel.signature.key_id) +
         " signature_ref=" +
         detail::escape(panel.signature.signature_ref) + "\n";
  return result;
}

// Strict, transactional parse: on any refusal the
// target panel is left untouched.
inline std::string deserialize_panel(const std::string& text,
                                     HotReloadPanel* panel) {
  const std::vector<std::string> lines = detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string("HotReloadDeserializeInvalid:line=") +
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
  if (lines.size() < 2 || lines[0] != "hotreload71-panel v1")
    return "HotReloadDeserializeInvalid:line=1:reason=header";
  if (lines[1] != "applied=false")
    return "HotReloadDeserializeInvalid:line=2:reason="
           "applied_not_false";
  cursor = 2;
  HotReloadPanel next;
  next.deltas.clear();
  std::vector<std::string> fields;
  std::string value;
  std::int64_t i64 = 0;
  std::uint64_t u64 = 0;
  const auto bool_field = [&fields, &value](std::size_t index,
                                            const char* key,
                                            bool* out) {
    return detail::field_value(fields, index, key, &value) &&
           detail::parse_bool(value, out);
  };
  const auto int_field = [&fields, &value, &i64](
                             std::size_t index, const char* key,
                             int* out) {
    if (!detail::field_value(fields, index, key, &value) ||
        !detail::parse_i64(value, &i64) || i64 < -2147483648ll ||
        i64 > 2147483647ll)
      return false;
    *out = static_cast<int>(i64);
    return true;
  };
  const auto u64_field = [&fields, &value, &u64](
                             std::size_t index, const char* key,
                             std::uint64_t* out) {
    if (!detail::field_value(fields, index, key, &value) ||
        !detail::parse_u64(value, &u64))
      return false;
    *out = u64;
    return true;
  };
  const auto hex_field = [&fields, &value, &u64](
                             std::size_t index, const char* key,
                             std::uint64_t* out) {
    if (!detail::field_value(fields, index, key, &value) ||
        !detail::parse_hex64(value, &u64))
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
  if (!next_fields("versions", 6, &fields) ||
      !semver_field(1, "current", &next.current_version) ||
      !semver_field(2, "target", &next.target_version) ||
      !detail::field_value(fields, 3, "channel", &value) ||
      !detail::channel_from(value, &next.channel) ||
      !detail::field_value(fields, 4, "kind", &value) ||
      !detail::kind_from(value, &next.kind) ||
      !detail::field_value(fields, 5, "window", &value) ||
      !detail::window_from(value, &next.window) ||
      !bool_field(6, "requires_restart", &next.requires_restart))
    return fail("versions_line");
  std::uint64_t delta_count = 0;
  if (!next_fields("manifest", 2, &fields) ||
      !u64_field(1, "count", &delta_count) || delta_count > 100000 ||
      !hex_field(2, "checksum", &next.manifest_checksum))
    return fail("manifest_line");
  for (std::uint64_t i = 0; i < delta_count; ++i) {
    DeltaEntry entry;
    if (!next_fields("delta", 4, &fields) ||
        !text_field(1, "path", &entry.path) ||
        !detail::field_value(fields, 2, "action", &value) ||
        !detail::action_from(value, &entry.action) ||
        !u64_field(3, "size_bytes", &entry.size_bytes) ||
        !hex_field(4, "checksum", &entry.checksum))
      return fail("delta_line");
    next.deltas.push_back(entry);
  }
  if (!next_fields("rollback", 4, &fields) ||
      !text_field(1, "point_id", &next.rollback.point_id) ||
      !semver_field(2, "from", &next.rollback.from_version) ||
      !u64_field(3, "snapshot_bytes",
                 &next.rollback.snapshot_bytes) ||
      !int_field(4, "retain_days", &next.rollback.retain_days))
    return fail("rollback_line");
  if (!next_fields("signature", 3, &fields) ||
      !text_field(1, "algorithm", &next.signature.algorithm) ||
      !text_field(2, "key_id", &next.signature.key_id) ||
      !text_field(3, "signature_ref",
                  &next.signature.signature_ref))
    return fail("signature_line");
  if (cursor != lines.size()) return fail("trailing_lines");
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

}  // namespace wf::editor::hotreload71
