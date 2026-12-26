#pragma once

// Shuttleforge editor step 20 (seventieth cut,
// 2026-12-26): cloud save panel, data layer. Save
// slots (size, version, timestamp, device, sync
// state), the conflict-resolution policy, the sync
// state machine (idle / pending upload / pending
// download / syncing / conflict / error / offline,
// illegal transitions refused by name), quota
// accounting (per-slot cap and total quota) and a
// per-slot checksum are authored with range checks
// and cross-field contradictions refused by name
// (quota exceeded, conflict state under an automatic
// policy, error state without an error code, empty
// slot carrying a version, auto-sync interval with
// auto-sync off, encryption without a key
// reference). A checksum mismatch -- tampered or
// unsealed slot data -- refuses the panel by name.
// Conflict resolution is a deterministic pure
// function of versions, timestamps, device ids and
// policy. Edits are transactional: a refused edit
// leaves the panel untouched. Serialisation is
// deterministic (fixed field order, exact integer
// round-trip) and deserialise is strict and
// transactional.
//
// Caliber, in plain fields: synced=false
// everywhere. Nothing here opens a network
// connection or moves a byte; sync_now is refused
// by name. Header-only; real-window panel rendering,
// real network and real cloud storage NOT_VERIFIED.

#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace wf::editor::cloudsave70 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealNetworkVerified = false;
inline constexpr bool kRealCloudVerified = false;
inline constexpr std::size_t kMaxSlots = 64;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr std::uint64_t kMaxQuotaBytes =
    1099511627776ull;  // 1 TiB authored cap.
inline constexpr int kMinSyncIntervalSec = 60;
inline constexpr int kMaxSyncIntervalSec = 86400;
inline constexpr int kMaxRetentionVersions = 100;

enum class ConflictPolicy {
  LastWriteWins,
  KeepLocal,
  KeepRemote,
  Manual,
  Merge
};
enum class SyncState {
  Idle,
  PendingUpload,
  PendingDownload,
  Syncing,
  Conflict,
  Error,
  Offline
};
enum class Resolution {
  NoConflict,
  KeepLocal,
  KeepRemote,
  ManualRequired,
  MergeRequired
};

inline const char* conflict_policy_name(ConflictPolicy policy) {
  switch (policy) {
    case ConflictPolicy::LastWriteWins: return "last_write_wins";
    case ConflictPolicy::KeepLocal: return "keep_local";
    case ConflictPolicy::KeepRemote: return "keep_remote";
    case ConflictPolicy::Manual: return "manual";
    case ConflictPolicy::Merge: return "merge";
  }
  return "unknown";
}
inline const char* sync_state_name(SyncState state) {
  switch (state) {
    case SyncState::Idle: return "idle";
    case SyncState::PendingUpload: return "pending_upload";
    case SyncState::PendingDownload: return "pending_download";
    case SyncState::Syncing: return "syncing";
    case SyncState::Conflict: return "conflict";
    case SyncState::Error: return "error";
    case SyncState::Offline: return "offline";
  }
  return "unknown";
}
inline const char* resolution_name(Resolution resolution) {
  switch (resolution) {
    case Resolution::NoConflict: return "no_conflict";
    case Resolution::KeepLocal: return "keep_local";
    case Resolution::KeepRemote: return "keep_remote";
    case Resolution::ManualRequired: return "manual_required";
    case Resolution::MergeRequired: return "merge_required";
  }
  return "unknown";
}

// The sync state machine. Same-state is a no-op and
// always legal; everything else follows the arrows
// authored here and nowhere else.
inline bool transition_legal(SyncState from, SyncState to) {
  if (from == to) return true;
  switch (from) {
    case SyncState::Idle:
      return to == SyncState::PendingUpload ||
             to == SyncState::PendingDownload ||
             to == SyncState::Offline;
    case SyncState::PendingUpload:
    case SyncState::PendingDownload:
      return to == SyncState::Syncing ||
             to == SyncState::Idle || to == SyncState::Error ||
             to == SyncState::Offline;
    case SyncState::Syncing:
      return to == SyncState::Idle ||
             to == SyncState::Conflict ||
             to == SyncState::Error || to == SyncState::Offline;
    case SyncState::Conflict:
      return to == SyncState::PendingUpload ||
             to == SyncState::PendingDownload ||
             to == SyncState::Idle;
    case SyncState::Error:
      return to == SyncState::Idle ||
             to == SyncState::PendingUpload ||
             to == SyncState::PendingDownload ||
             to == SyncState::Offline;
    case SyncState::Offline:
      return to == SyncState::Idle;
  }
  return false;
}

struct QuotaSettings {
  std::uint64_t quota_bytes = 104857600ull;       // 100 MiB.
  std::uint64_t max_slot_bytes = 10485760ull;     // 10 MiB.
  int max_slots = 16;
  // Kept historical versions per slot, 1..100.
  int retention_versions = 5;
  bool operator==(const QuotaSettings& o) const {
    return quota_bytes == o.quota_bytes &&
           max_slot_bytes == o.max_slot_bytes &&
           max_slots == o.max_slots &&
           retention_versions == o.retention_versions;
  }
};

struct SyncSettings {
  ConflictPolicy policy = ConflictPolicy::LastWriteWins;
  bool auto_sync = true;
  // 60..86400 when auto-sync is on, exactly 0 off.
  int sync_interval_sec = 300;
  bool encryption_enabled = false;
  // Key reference id; required when encryption is
  // on, empty when it is off. Never key material.
  std::string key_ref;
  bool operator==(const SyncSettings& o) const {
    return policy == o.policy && auto_sync == o.auto_sync &&
           sync_interval_sec == o.sync_interval_sec &&
           encryption_enabled == o.encryption_enabled &&
           key_ref == o.key_ref;
  }
};

// One authored cloud save slot. An empty slot has
// size 0, version 0, no timestamp, no device and
// state idle; a written slot has all of them.
struct SaveSlot {
  std::string id;
  std::string display_name;
  std::uint64_t size_bytes = 0;
  std::uint64_t version = 0;
  std::int64_t updated_at_unix = 0;
  std::string device_id;
  SyncState state = SyncState::Idle;
  // Non-empty exactly when state is error.
  std::string error_code;
  // FNV-1a over the canonical slot fields below;
  // 0 means unsealed and never validates.
  std::uint32_t checksum = 0;
  bool empty() const { return size_bytes == 0; }
  bool operator==(const SaveSlot& o) const {
    return id == o.id && display_name == o.display_name &&
           size_bytes == o.size_bytes && version == o.version &&
           updated_at_unix == o.updated_at_unix &&
           device_id == o.device_id && state == o.state &&
           error_code == o.error_code && checksum == o.checksum;
  }
};

struct CloudSavePanel {
  QuotaSettings quota;
  SyncSettings sync;
  std::vector<SaveSlot> slots;
  // Plain caliber: authoring data only, never
  // synced anywhere by this layer.
  bool synced = false;
  const SaveSlot* find_slot(const std::string& id) const {
    for (const SaveSlot& entry : slots)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  bool operator==(const CloudSavePanel& o) const {
    return quota == o.quota && sync == o.sync &&
           slots == o.slots && synced == o.synced;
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
inline bool valid_name(const std::string& name) {
  if (name.empty() || name.size() > kMaxIdLength) return false;
  for (unsigned char c : name)
    if (c < 0x20 || c == 0x7F) return false;
  return name.front() != ' ' && name.back() != ' ';
}
inline std::string fmt(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%g",
                static_cast<double>(value));
  return buf;
}
inline void fnv_mix(std::uint32_t* hash,
                    const std::string& text) {
  for (unsigned char c : text) {
    *hash ^= c;
    *hash *= 16777619u;
  }
  *hash ^= 0xFFu;
  *hash *= 16777619u;
}
}  // namespace detail

// Canonical checksum over every slot field except
// the checksum itself. Deterministic across runs.
inline std::uint32_t slot_checksum(const SaveSlot& slot) {
  std::uint32_t hash = 2166136261u;
  detail::fnv_mix(&hash, "cloudsave70-slot");
  detail::fnv_mix(&hash, slot.id);
  detail::fnv_mix(&hash, slot.display_name);
  detail::fnv_mix(&hash, std::to_string(slot.size_bytes));
  detail::fnv_mix(&hash, std::to_string(slot.version));
  detail::fnv_mix(&hash, std::to_string(slot.updated_at_unix));
  detail::fnv_mix(&hash, slot.device_id);
  detail::fnv_mix(&hash, sync_state_name(slot.state));
  detail::fnv_mix(&hash, slot.error_code);
  return hash == 0 ? 1 : hash;
}

// Re-seal after a legitimate authored edit.
inline void seal_slot(SaveSlot* slot) {
  slot->checksum = slot_checksum(*slot);
}

// Default panel: one written slot pending upload,
// one empty slot, last-write-wins, 100 MiB quota.
inline CloudSavePanel default_panel() {
  CloudSavePanel panel;
  SaveSlot main_slot;
  main_slot.id = "slot_main";
  main_slot.display_name = "Main save";
  main_slot.size_bytes = 2097152ull;
  main_slot.version = 7;
  main_slot.updated_at_unix = 1766707200;
  main_slot.device_id = "device_a";
  main_slot.state = SyncState::PendingUpload;
  seal_slot(&main_slot);
  panel.slots.push_back(main_slot);
  SaveSlot empty_slot;
  empty_slot.id = "slot_empty";
  empty_slot.display_name = "Empty slot";
  seal_slot(&empty_slot);
  panel.slots.push_back(empty_slot);
  return panel;
}

inline std::uint64_t quota_used_bytes(
    const CloudSavePanel& panel) {
  std::uint64_t used = 0;
  for (const SaveSlot& slot : panel.slots)
    used += slot.size_bytes;
  return used;
}
inline std::uint64_t quota_free_bytes(
    const CloudSavePanel& panel) {
  const std::uint64_t used = quota_used_bytes(panel);
  return used >= panel.quota.quota_bytes
             ? 0
             : panel.quota.quota_bytes - used;
}
inline float quota_used_percent(const CloudSavePanel& panel) {
  if (panel.quota.quota_bytes == 0) return 100.0f;
  return 100.0f * static_cast<float>(quota_used_bytes(panel)) /
         static_cast<float>(panel.quota.quota_bytes);
}

// Deterministic conflict resolution. Identical
// version, timestamp and device is no conflict;
// otherwise the policy decides, with device id as
// the last-write-wins tie-break so equal timestamps
// still resolve the same way on every device.
struct ConflictInput {
  std::uint64_t local_version = 0;
  std::int64_t local_updated_at_unix = 0;
  std::string local_device_id;
  std::uint64_t remote_version = 0;
  std::int64_t remote_updated_at_unix = 0;
  std::string remote_device_id;
};
inline Resolution resolve_conflict(ConflictPolicy policy,
                                   const ConflictInput& input) {
  if (input.local_version == input.remote_version &&
      input.local_updated_at_unix ==
          input.remote_updated_at_unix &&
      input.local_device_id == input.remote_device_id)
    return Resolution::NoConflict;
  switch (policy) {
    case ConflictPolicy::KeepLocal:
      return Resolution::KeepLocal;
    case ConflictPolicy::KeepRemote:
      return Resolution::KeepRemote;
    case ConflictPolicy::Manual:
      return Resolution::ManualRequired;
    case ConflictPolicy::Merge:
      return Resolution::MergeRequired;
    case ConflictPolicy::LastWriteWins:
      break;
  }
  if (input.local_updated_at_unix !=
      input.remote_updated_at_unix)
    return input.local_updated_at_unix >
                   input.remote_updated_at_unix
               ? Resolution::KeepLocal
               : Resolution::KeepRemote;
  if (input.local_version != input.remote_version)
    return input.local_version > input.remote_version
               ? Resolution::KeepLocal
               : Resolution::KeepRemote;
  return input.local_device_id >= input.remote_device_id
             ? Resolution::KeepLocal
             : Resolution::KeepRemote;
}

inline std::string validate_quota(const QuotaSettings& quota) {
  if (quota.quota_bytes == 0 ||
      quota.quota_bytes > kMaxQuotaBytes)
    return "CloudSaveQuotaBytesInvalid:quota_bytes=" +
           std::to_string(quota.quota_bytes) + ":range=1.." +
           std::to_string(kMaxQuotaBytes);
  if (quota.max_slot_bytes == 0 ||
      quota.max_slot_bytes > quota.quota_bytes)
    return "CloudSaveMaxSlotBytesInvalid:max_slot_bytes=" +
           std::to_string(quota.max_slot_bytes) +
           ":quota_bytes=" + std::to_string(quota.quota_bytes);
  if (quota.max_slots < 1 ||
      quota.max_slots > static_cast<int>(kMaxSlots))
    return "CloudSaveMaxSlotsInvalid:max_slots=" +
           std::to_string(quota.max_slots) + ":range=1.." +
           std::to_string(kMaxSlots);
  if (quota.retention_versions < 1 ||
      quota.retention_versions > kMaxRetentionVersions)
    return "CloudSaveRetentionInvalid:retention_versions=" +
           std::to_string(quota.retention_versions) +
           ":range=1.." + std::to_string(kMaxRetentionVersions);
  return "";
}

inline std::string validate_sync(const SyncSettings& sync) {
  if (sync.auto_sync) {
    if (sync.sync_interval_sec < kMinSyncIntervalSec ||
        sync.sync_interval_sec > kMaxSyncIntervalSec)
      return "CloudSaveSyncIntervalInvalid:sync_interval_sec=" +
             std::to_string(sync.sync_interval_sec) +
             ":range=" + std::to_string(kMinSyncIntervalSec) +
             ".." + std::to_string(kMaxSyncIntervalSec);
  } else if (sync.sync_interval_sec != 0) {
    return "CloudSaveSyncIntervalWhileAutoSyncOff"
           ":auto_sync=false:sync_interval_sec=" +
           std::to_string(sync.sync_interval_sec);
  }
  if (sync.encryption_enabled) {
    if (!detail::valid_id(sync.key_ref))
      return "CloudSaveEncryptionWithoutKeyRef"
             ":encryption_enabled=true:key_ref=" + sync.key_ref;
  } else if (!sync.key_ref.empty()) {
    return "CloudSaveKeyRefWhileEncryptionOff"
           ":encryption_enabled=false:key_ref=" + sync.key_ref;
  }
  return "";
}

inline std::string validate_slot(const CloudSavePanel& panel,
                                 const SaveSlot& slot) {
  if (!detail::valid_id(slot.id))
    return "CloudSaveSlotIdInvalid:id=" + slot.id;
  if (!detail::valid_name(slot.display_name))
    return "CloudSaveSlotNameInvalid:id=" + slot.id +
           ":display_name=" + slot.display_name;
  if (slot.size_bytes > panel.quota.max_slot_bytes)
    return "CloudSaveSlotOverSizeCap:id=" + slot.id +
           ":size_bytes=" + std::to_string(slot.size_bytes) +
           ":max_slot_bytes=" +
           std::to_string(panel.quota.max_slot_bytes);
  if (slot.empty()) {
    if (slot.version != 0 || slot.updated_at_unix != 0 ||
        !slot.device_id.empty() ||
        slot.state != SyncState::Idle)
      return "CloudSaveEmptySlotWithData:id=" + slot.id +
             ":version=" + std::to_string(slot.version) +
             ":updated_at_unix=" +
             std::to_string(slot.updated_at_unix) +
             ":device_id=" + slot.device_id +
             ":state=" + sync_state_name(slot.state);
  } else {
    if (slot.version == 0)
      return "CloudSaveWrittenSlotVersionZero:id=" + slot.id +
             ":size_bytes=" + std::to_string(slot.size_bytes);
    if (slot.updated_at_unix <= 0)
      return "CloudSaveWrittenSlotWithoutTimestamp:id=" +
             slot.id + ":updated_at_unix=" +
             std::to_string(slot.updated_at_unix);
    if (!detail::valid_id(slot.device_id))
      return "CloudSaveSlotDeviceIdInvalid:id=" + slot.id +
             ":device_id=" + slot.device_id;
  }
  if (slot.state == SyncState::Error) {
    if (!detail::valid_id(slot.error_code))
      return "CloudSaveErrorStateWithoutCode:id=" + slot.id +
             ":error_code=" + slot.error_code;
  } else if (!slot.error_code.empty()) {
    return "CloudSaveErrorCodeOutsideErrorState:id=" + slot.id +
           ":state=" + sync_state_name(slot.state) +
           ":error_code=" + slot.error_code;
  }
  if (slot.state == SyncState::Conflict &&
      panel.sync.policy != ConflictPolicy::Manual &&
      panel.sync.policy != ConflictPolicy::Merge)
    return "CloudSaveConflictUnderAutomaticPolicy:id=" + slot.id +
           ":policy=" +
           conflict_policy_name(panel.sync.policy) +
           ":expected=manual_or_merge";
  const std::uint32_t expected = slot_checksum(slot);
  if (slot.checksum != expected)
    return "CloudSaveChecksumMismatch:id=" + slot.id +
           ":checksum=" + std::to_string(slot.checksum) +
           ":expected=" + std::to_string(expected) +
           ":tampered_or_unsealed=true";
  return "";
}

inline std::string validate_panel(const CloudSavePanel& panel) {
  if (panel.synced)
    return "CloudSaveSyncedInDataLayer:synced=true"
           ":expected=false";
  std::string err = validate_quota(panel.quota);
  if (!err.empty()) return err;
  err = validate_sync(panel.sync);
  if (!err.empty()) return err;
  if (panel.slots.size() >
      static_cast<std::size_t>(panel.quota.max_slots))
    return "CloudSaveSlotCountOverQuota:count=" +
           std::to_string(panel.slots.size()) + ":max_slots=" +
           std::to_string(panel.quota.max_slots);
  for (std::size_t i = 0; i < panel.slots.size(); ++i) {
    err = validate_slot(panel, panel.slots[i]);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.slots.size(); ++j)
      if (panel.slots[j].id == panel.slots[i].id)
        return "CloudSaveSlotIdDuplicate:id=" + panel.slots[i].id;
  }
  const std::uint64_t used = quota_used_bytes(panel);
  if (used > panel.quota.quota_bytes)
    return "CloudSaveQuotaExceeded:used_bytes=" +
           std::to_string(used) + ":quota_bytes=" +
           std::to_string(panel.quota.quota_bytes);
  return "";
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string set_quota(CloudSavePanel* panel,
                             const QuotaSettings& quota) {
  CloudSavePanel next = *panel;
  next.quota = quota;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_sync(CloudSavePanel* panel,
                            const SyncSettings& sync) {
  CloudSavePanel next = *panel;
  next.sync = sync;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_slot(CloudSavePanel* panel,
                            const SaveSlot& slot) {
  CloudSavePanel next = *panel;
  next.slots.push_back(slot);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_slot(CloudSavePanel* panel,
                               const std::string& id) {
  if (panel->find_slot(id) == nullptr)
    return "CloudSaveSlotUnknown:id=" + id;
  CloudSavePanel next = *panel;
  std::vector<SaveSlot> kept;
  for (const SaveSlot& entry : next.slots)
    if (entry.id != id) kept.push_back(entry);
  next.slots = kept;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

// Author a local write: version bumps by one, the
// slot reseals and lands in pending_upload. Quota
// and size cap still gate the write by name.
inline std::string write_slot(CloudSavePanel* panel,
                              const std::string& id,
                              std::uint64_t size_bytes,
                              std::int64_t updated_at_unix,
                              const std::string& device_id) {
  if (panel->find_slot(id) == nullptr)
    return "CloudSaveSlotUnknown:id=" + id;
  if (size_bytes == 0)
    return "CloudSaveWriteEmpty:id=" + id + ":size_bytes=0";
  CloudSavePanel next = *panel;
  for (SaveSlot& slot : next.slots) {
    if (slot.id != id) continue;
    if (slot.state == SyncState::Syncing ||
        slot.state == SyncState::Conflict)
      return "CloudSaveWriteWhileBusy:id=" + id + ":state=" +
             sync_state_name(slot.state);
    slot.size_bytes = size_bytes;
    slot.version += 1;
    slot.updated_at_unix = updated_at_unix;
    slot.device_id = device_id;
    slot.state = SyncState::PendingUpload;
    slot.error_code.clear();
    seal_slot(&slot);
  }
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

// Move one slot through the sync state machine.
// Entering error requires a code; leaving error
// clears it. The slot reseals on every move.
inline std::string advance_state(CloudSavePanel* panel,
                                 const std::string& id,
                                 SyncState to,
                                 const std::string& error_code) {
  const SaveSlot* current = panel->find_slot(id);
  if (current == nullptr)
    return "CloudSaveSlotUnknown:id=" + id;
  if (!transition_legal(current->state, to))
    return "CloudSaveTransitionIllegal:id=" + id + ":from=" +
           sync_state_name(current->state) +
           ":to=" + sync_state_name(to);
  CloudSavePanel next = *panel;
  for (SaveSlot& slot : next.slots) {
    if (slot.id != id) continue;
    slot.state = to;
    slot.error_code =
        to == SyncState::Error ? error_code : std::string();
    seal_slot(&slot);
  }
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

struct CloudSaveReport {
  std::string error;
  std::size_t slot_count = 0;
  std::size_t written_count = 0;
  std::size_t pending_count = 0;
  std::size_t conflict_count = 0;
  std::uint64_t used_bytes = 0;
  std::uint64_t free_bytes = 0;
  float used_percent = 0.0f;
  // Report only: nothing is synced anywhere.
  bool synced = false;
  bool ok() const { return error.empty(); }
};

inline CloudSaveReport report_cloudsave(
    const CloudSavePanel& panel) {
  CloudSaveReport report;
  report.error = validate_panel(panel);
  if (!report.error.empty()) return report;
  report.slot_count = panel.slots.size();
  for (const SaveSlot& slot : panel.slots) {
    if (!slot.empty()) ++report.written_count;
    if (slot.state == SyncState::PendingUpload ||
        slot.state == SyncState::PendingDownload)
      ++report.pending_count;
    if (slot.state == SyncState::Conflict)
      ++report.conflict_count;
  }
  report.used_bytes = quota_used_bytes(panel);
  report.free_bytes = quota_free_bytes(panel);
  report.used_percent = quota_used_percent(panel);
  return report;
}

// Syncing with a real cloud is outside the data
// layer and is refused by name.
inline std::string sync_now(const CloudSavePanel& panel) {
  const CloudSaveReport report = report_cloudsave(panel);
  return "CloudSaveSyncRefused:synced=" +
         std::string(panel.synced ? "true" : "false") +
         ":slots=" + std::to_string(panel.slots.size()) +
         ":pending=" + std::to_string(report.pending_count) +
         ":policy=" + conflict_policy_name(panel.sync.policy) +
         ":real_network=NOT_VERIFIED"
         ":real_cloud=NOT_VERIFIED";
}

inline std::string describe_panel(const CloudSavePanel& panel) {
  const CloudSaveReport report = report_cloudsave(panel);
  return "CloudSavePanel policy=" +
         std::string(conflict_policy_name(panel.sync.policy)) +
         " slots=" + std::to_string(report.slot_count) +
         " written=" + std::to_string(report.written_count) +
         " pending=" + std::to_string(report.pending_count) +
         " conflicts=" + std::to_string(report.conflict_count) +
         " used_bytes=" + std::to_string(report.used_bytes) +
         " quota_bytes=" +
         std::to_string(panel.quota.quota_bytes) +
         " used_percent=" + detail::fmt(report.used_percent) +
         " synced=false"
         " real_window=NOT_VERIFIED"
         " real_network=NOT_VERIFIED"
         " real_cloud=NOT_VERIFIED";
}

// ---- Deterministic serialization -------------------
// Line format, fields in fixed order, strings
// percent-escaped (empty string is "~", a literal
// '~' escapes to %7E). Same panel always serializes
// to the same bytes; deserialize is strict about
// structure and transactional on the target panel,
// and a tampered checksum refuses by name.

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
  if (errno != 0 || end == text.c_str() || *end != '\0' ||
      !std::isfinite(parsed))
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
inline bool parse_bool(const std::string& text, bool* value) {
  if (text == "0") { *value = false; return true; }
  if (text == "1") { *value = true; return true; }
  return false;
}
inline const char* bool_text(bool value) {
  return value ? "1" : "0";
}
inline bool conflict_policy_from(const std::string& name,
                                 ConflictPolicy* out) {
  if (name == "last_write_wins")
    *out = ConflictPolicy::LastWriteWins;
  else if (name == "keep_local") *out = ConflictPolicy::KeepLocal;
  else if (name == "keep_remote")
    *out = ConflictPolicy::KeepRemote;
  else if (name == "manual") *out = ConflictPolicy::Manual;
  else if (name == "merge") *out = ConflictPolicy::Merge;
  else return false;
  return true;
}
inline bool sync_state_from(const std::string& name,
                            SyncState* out) {
  if (name == "idle") *out = SyncState::Idle;
  else if (name == "pending_upload")
    *out = SyncState::PendingUpload;
  else if (name == "pending_download")
    *out = SyncState::PendingDownload;
  else if (name == "syncing") *out = SyncState::Syncing;
  else if (name == "conflict") *out = SyncState::Conflict;
  else if (name == "error") *out = SyncState::Error;
  else if (name == "offline") *out = SyncState::Offline;
  else return false;
  return true;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool synced = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_panel(
    const CloudSavePanel& panel) {
  SerializeResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  std::string& out = result.text;
  out += "cloudsave70-panel v1\n";
  out += "synced=false\n";
  out += "quota quota_bytes=" +
         std::to_string(panel.quota.quota_bytes) +
         " max_slot_bytes=" +
         std::to_string(panel.quota.max_slot_bytes) +
         " max_slots=" + std::to_string(panel.quota.max_slots) +
         " retention_versions=" +
         std::to_string(panel.quota.retention_versions) + "\n";
  out += "sync policy=" +
         std::string(conflict_policy_name(panel.sync.policy)) +
         " auto_sync=" +
         std::string(detail::bool_text(panel.sync.auto_sync)) +
         " sync_interval_sec=" +
         std::to_string(panel.sync.sync_interval_sec) +
         " encryption_enabled=" +
         std::string(
             detail::bool_text(panel.sync.encryption_enabled)) +
         " key_ref=" + detail::escape(panel.sync.key_ref) + "\n";
  out += "slots=" + std::to_string(panel.slots.size()) + "\n";
  for (const SaveSlot& slot : panel.slots) {
    out += "slot id=" + detail::escape(slot.id) +
           " display_name=" + detail::escape(slot.display_name) +
           " size_bytes=" + std::to_string(slot.size_bytes) +
           " version=" + std::to_string(slot.version) +
           " updated_at_unix=" +
           std::to_string(slot.updated_at_unix) +
           " device_id=" + detail::escape(slot.device_id) +
           " state=" + sync_state_name(slot.state) +
           " error_code=" + detail::escape(slot.error_code) +
           " checksum=" + std::to_string(slot.checksum) + "\n";
  }
  return result;
}

// Strict, transactional parse: on any refusal the
// target panel is left untouched.
inline std::string deserialize_panel(const std::string& text,
                                     CloudSavePanel* panel) {
  const std::vector<std::string> lines =
      detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string("CloudSaveDeserializeInvalid:line=") +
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
  if (lines.size() < 2 || lines[0] != "cloudsave70-panel v1")
    return "CloudSaveDeserializeInvalid:line=1:reason=header";
  if (lines[1] != "synced=false")
    return "CloudSaveDeserializeInvalid:line=2:reason="
           "synced_not_false";
  cursor = 2;
  CloudSavePanel next;
  std::vector<std::string> fields;
  std::string value;
  std::uint64_t u64 = 0;
  std::int64_t i64 = 0;
  const auto str_field = [&fields, &value](std::size_t index,
                                           const char* key,
                                           std::string* out) {
    return detail::field_value(fields, index, key, &value) &&
           detail::unescape(value, out);
  };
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
        !detail::parse_i64(value, &i64) ||
        i64 < -2147483648ll || i64 > 2147483647ll)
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
  const auto i64_field = [&fields, &value, &i64](
                             std::size_t index, const char* key,
                             std::int64_t* out) {
    if (!detail::field_value(fields, index, key, &value) ||
        !detail::parse_i64(value, &i64))
      return false;
    *out = i64;
    return true;
  };
  if (!next_fields("quota", 4, &fields) ||
      !u64_field(1, "quota_bytes", &next.quota.quota_bytes) ||
      !u64_field(2, "max_slot_bytes",
                 &next.quota.max_slot_bytes) ||
      !int_field(3, "max_slots", &next.quota.max_slots) ||
      !int_field(4, "retention_versions",
                 &next.quota.retention_versions))
    return fail("quota_line");
  if (!next_fields("sync", 5, &fields) ||
      !detail::field_value(fields, 1, "policy", &value) ||
      !detail::conflict_policy_from(value, &next.sync.policy) ||
      !bool_field(2, "auto_sync", &next.sync.auto_sync) ||
      !int_field(3, "sync_interval_sec",
                 &next.sync.sync_interval_sec) ||
      !bool_field(4, "encryption_enabled",
                  &next.sync.encryption_enabled) ||
      !str_field(5, "key_ref", &next.sync.key_ref))
    return fail("sync_line");
  std::uint64_t count = 0;
  {
    const std::string prefix = "slots=";
    if (cursor >= lines.size() ||
        lines[cursor].compare(0, prefix.size(), prefix) != 0 ||
        !detail::parse_u64(lines[cursor].substr(prefix.size()),
                           &count) ||
        count > kMaxSlots)
      return fail("slots_count");
    ++cursor;
  }
  for (std::uint64_t i = 0; i < count; ++i) {
    SaveSlot slot;
    std::uint64_t checksum = 0;
    if (!next_fields("slot", 9, &fields) ||
        !str_field(1, "id", &slot.id) ||
        !str_field(2, "display_name", &slot.display_name) ||
        !u64_field(3, "size_bytes", &slot.size_bytes) ||
        !u64_field(4, "version", &slot.version) ||
        !i64_field(5, "updated_at_unix",
                   &slot.updated_at_unix) ||
        !str_field(6, "device_id", &slot.device_id) ||
        !detail::field_value(fields, 7, "state", &value) ||
        !detail::sync_state_from(value, &slot.state) ||
        !str_field(8, "error_code", &slot.error_code) ||
        !u64_field(9, "checksum", &checksum) ||
        checksum > 0xFFFFFFFFull)
      return fail("slot_line");
    slot.checksum = static_cast<std::uint32_t>(checksum);
    next.slots.push_back(slot);
  }
  if (cursor != lines.size()) return fail("trailing_lines");
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

}  // namespace wf::editor::cloudsave70
