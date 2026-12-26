#pragma once

// Shuttleforge editor step 13 (sixty-third cut,
// 2026-12-26): save panel, data layer.
// Slots (id, display name, timestamp, schema
// version, in-memory payload, checksum), schema
// version validation with a recorded migration chain
// (which from-version steps exist; the path to the
// current version is computed and a missing step is
// refused by name), checksum integrity (a tampered
// payload or a restored slot whose checksum does not
// match is refused by name), and occupancy /
// overwrite-confirmation gates. Edits are
// transactional: a refused edit leaves the panel
// untouched, and a corrupt restore never overwrites
// a good slot.
//
// Adaptation, not a rewrite: the runtime save layer
// is wf::world in world/save_versioning.h (WFSV
// envelope with CRC32, MigrationChain, SlotManager
// over an in-memory byte store) plus the chunk
// directory save in world/world_save.h. This panel
// reuses wf::world::crc32 and
// wf::world::kSaveDocCurrentVersion so checksums and
// the current schema version cannot drift from the
// runtime, but it records authoring metadata only:
// payloads stay in memory, no file is written or
// read, and flush_to_disk is refused by name.
// Header-only; real-window panel rendering and real
// file IO NOT_VERIFIED. written_to_disk=false is
// written in plain fields, never implied. CRC32 is
// corruption detection, not authentication.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/world/save_versioning.h"

namespace wf::editor::save63 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealFileIoVerified = false;
inline constexpr std::size_t kMaxSlots = 64;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr std::size_t kMaxNameLength = 128;
inline constexpr std::size_t kMaxPayloadBytes =
    16u * 1024u * 1024u;
// Timestamps are unix seconds; the cap (2100-01-01)
// catches millisecond/microsecond mix-ups by name.
inline constexpr std::int64_t kMaxTimestampUnix = 4102444800;
// Current schema version, shared with the runtime
// envelope so the panel cannot invent its own.
inline constexpr std::uint32_t kCurrentVersion =
    wf::world::kSaveDocCurrentVersion;

struct Slot {
  std::string id;
  std::string name;  // display name, free text
  std::int64_t timestamp_unix = 0;
  std::uint32_t version = kCurrentVersion;
  // In-memory payload bytes; never written to disk
  // by this layer.
  std::string payload;
  // crc32 over version + payload (see checksum_of);
  // maintained by write_slot / checked by
  // restore_slot and verify_slot.
  std::uint32_t checksum = 0;
  bool occupied() const { return !payload.empty(); }
  bool operator==(const Slot& o) const {
    return id == o.id && name == o.name &&
           timestamp_unix == o.timestamp_unix &&
           version == o.version && payload == o.payload &&
           checksum == o.checksum;
  }
};

struct SavePanel {
  std::vector<Slot> slots;
  // Recorded migration steps: a step from version v
  // migrates v -> v+1. Kept sorted, duplicates
  // refused; the steps themselves (document
  // transforms) live in wf::world::MigrationChain.
  std::vector<std::uint32_t> migration_from_versions;
  // Plain caliber: nothing reached a disk.
  bool written_to_disk = false;
  const Slot* find_slot(const std::string& id) const {
    for (const Slot& slot : slots)
      if (slot.id == id) return &slot;
    return nullptr;
  }
  bool has_migration_step(std::uint32_t from_version) const {
    return std::find(migration_from_versions.begin(),
                     migration_from_versions.end(),
                     from_version) !=
           migration_from_versions.end();
  }
  bool operator==(const SavePanel& o) const {
    return slots == o.slots &&
           migration_from_versions ==
               o.migration_from_versions &&
           written_to_disk == o.written_to_disk;
  }
};

// Checksum covers the schema version as well as the
// payload, so re-labelling an old payload as current
// is tampering too. Same CRC32 as the runtime WFSV
// envelope (wf::world::crc32).
inline std::uint32_t checksum_of(std::uint32_t version,
                                 const std::string& payload) {
  std::string framed = "WFSV-panel:";
  framed += std::to_string(version);
  framed += ':';
  framed += payload;
  return wf::world::crc32(framed);
}

namespace detail {
inline bool valid_id(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-';
    if (!ok) return false;
  }
  return true;
}
inline std::string hex32(std::uint32_t value) {
  char buf[16];
  std::snprintf(buf, sizeof(buf), "0x%08x", value);
  return buf;
}
}  // namespace detail

// Field validation shared by write / restore; the
// checksum itself is checked by the callers that
// receive one (restore) or maintain one (write).
inline std::string validate_slot_fields(const Slot& slot) {
  if (!detail::valid_id(slot.id))
    return "SaveSlotIdInvalid:id=" + slot.id;
  const std::string where = "id=" + slot.id;
  if (slot.name.empty() ||
      slot.name.size() > kMaxNameLength)
    return "SaveSlotNameInvalid:" + where +
           ":name_length=" +
           std::to_string(slot.name.size()) + ":max=" +
           std::to_string(kMaxNameLength);
  if (slot.timestamp_unix < 0 ||
      slot.timestamp_unix > kMaxTimestampUnix)
    return "SaveSlotTimestampOutOfRange:" + where +
           ":timestamp_unix=" +
           std::to_string(slot.timestamp_unix) +
           ":range=0.." + std::to_string(kMaxTimestampUnix);
  if (slot.version == 0)
    return "SaveVersionInvalid:" + where + ":version=0";
  if (slot.version > kCurrentVersion)
    return "SaveVersionTooNew:" + where +
           ":version=" + std::to_string(slot.version) +
           ":current=" + std::to_string(kCurrentVersion);
  if (slot.payload.empty())
    return "SaveSlotPayloadEmpty:" + where;
  if (slot.payload.size() > kMaxPayloadBytes)
    return "SaveSlotPayloadTooLarge:" + where +
           ":bytes=" + std::to_string(slot.payload.size()) +
           ":max=" + std::to_string(kMaxPayloadBytes);
  return "";
}

inline std::string validate_panel(const SavePanel& panel) {
  if (panel.written_to_disk)
    return "SaveWrittenToDiskInDataLayer:"
           "written_to_disk=true:real_file_io="
           "NOT_VERIFIED";
  if (panel.slots.size() > kMaxSlots)
    return "SaveSlotCountInvalid:count=" +
           std::to_string(panel.slots.size()) + ":max=" +
           std::to_string(kMaxSlots);
  for (std::size_t i = 0; i < panel.slots.size(); ++i) {
    const Slot& slot = panel.slots[i];
    const std::string err = validate_slot_fields(slot);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.slots.size(); ++j)
      if (panel.slots[j].id == slot.id)
        return "SaveSlotIdDuplicate:id=" + slot.id;
  }
  for (std::size_t i = 0;
       i < panel.migration_from_versions.size(); ++i) {
    const std::uint32_t from =
        panel.migration_from_versions[i];
    if (from == 0 || from >= kCurrentVersion)
      return "SaveMigrationStepInvalid:from_version=" +
             std::to_string(from) + ":current=" +
             std::to_string(kCurrentVersion);
    for (std::size_t j = i + 1;
         j < panel.migration_from_versions.size(); ++j)
      if (panel.migration_from_versions[j] == from)
        return "SaveMigrationStepDuplicate:from_version=" +
               std::to_string(from);
  }
  return "";
}

// Record that a migration step from_version ->
// from_version+1 exists. Transactional.
inline std::string register_migration_step(
    SavePanel* panel, std::uint32_t from_version) {
  SavePanel next = *panel;
  next.migration_from_versions.push_back(from_version);
  std::sort(next.migration_from_versions.begin(),
            next.migration_from_versions.end());
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

struct MigrationPath {
  std::string error;
  std::uint32_t from_version = 0;
  std::uint32_t to_version = kCurrentVersion;
  // Ordered from-versions to apply: from, from+1, ...
  std::vector<std::uint32_t> steps;
  bool ok() const { return error.empty(); }
  bool needs_migration() const { return !steps.empty(); }
};

// Version gate + migration chain record: a version
// newer than this build is refused, an older one
// needs every recorded step up to current, and the
// first missing step is named.
inline MigrationPath migration_path(const SavePanel& panel,
                                    std::uint32_t version) {
  MigrationPath path;
  path.from_version = version;
  const std::string panel_err = validate_panel(panel);
  if (!panel_err.empty()) {
    path.error = panel_err;
    return path;
  }
  if (version == 0) {
    path.error = "SaveVersionInvalid:version=0";
    return path;
  }
  if (version > kCurrentVersion) {
    path.error =
        "SaveVersionTooNew:version=" +
        std::to_string(version) + ":current=" +
        std::to_string(kCurrentVersion);
    return path;
  }
  for (std::uint32_t v = version; v < kCurrentVersion; ++v) {
    if (!panel.has_migration_step(v)) {
      path.error =
          "SaveMigrationStepMissing:from_version=" +
          std::to_string(v) + ":to_version=" +
          std::to_string(v + 1) + ":slot_version=" +
          std::to_string(version) + ":current=" +
          std::to_string(kCurrentVersion);
      path.steps.clear();
      return path;
    }
    path.steps.push_back(v);
  }
  return path;
}

namespace detail {
// Shared write path. When check_checksum is set the
// caller's checksum must already match (restore);
// otherwise it is computed here (fresh write). The
// overwrite gate runs before any mutation and the
// whole panel is validated before commit.
inline std::string store_slot(SavePanel* panel,
                              const Slot& input,
                              bool confirm_overwrite,
                              bool check_checksum) {
  const std::string field_err = validate_slot_fields(input);
  if (!field_err.empty()) return field_err;
  const std::uint32_t expected =
      checksum_of(input.version, input.payload);
  if (check_checksum && input.checksum != expected)
    return "SaveChecksumMismatch:id=" + input.id +
           ":stored=" + detail::hex32(input.checksum) +
           ":computed=" + detail::hex32(expected) +
           ":tampered_or_corrupt=true";
  const Slot* existing = panel->find_slot(input.id);
  if (existing != nullptr && existing->occupied() &&
      !confirm_overwrite)
    return "SaveSlotOverwriteNotConfirmed:id=" + input.id +
           ":existing_name=" + existing->name +
           ":confirm_overwrite=false";
  if (existing == nullptr &&
      panel->slots.size() >= kMaxSlots)
    return "SaveSlotCountInvalid:count=" +
           std::to_string(panel->slots.size()) + ":max=" +
           std::to_string(kMaxSlots);
  SavePanel next = *panel;
  Slot stored = input;
  stored.checksum = expected;
  bool replaced = false;
  for (Slot& slot : next.slots)
    if (slot.id == stored.id) {
      slot = stored;
      replaced = true;
    }
  if (!replaced) next.slots.push_back(stored);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
}  // namespace detail

// Fresh write: checksum computed here. Writing over
// an occupied slot without confirm_overwrite is
// refused by name; the old save survives.
inline std::string write_slot(SavePanel* panel,
                              const Slot& input,
                              bool confirm_overwrite) {
  return detail::store_slot(panel, input, confirm_overwrite,
                            /*check_checksum=*/false);
}

// Restore an externally supplied slot (backup import,
// sync): its checksum must match before anything is
// stored, so a tampered payload is refused and never
// overwrites a good slot.
inline std::string restore_slot(SavePanel* panel,
                                const Slot& input,
                                bool confirm_overwrite) {
  return detail::store_slot(panel, input, confirm_overwrite,
                            /*check_checksum=*/true);
}

// Integrity check of a stored slot: recomputes the
// checksum and names a mismatch as tamper/corruption.
inline std::string verify_slot(const SavePanel& panel,
                               const std::string& id) {
  const Slot* slot = panel.find_slot(id);
  if (slot == nullptr) return "SaveSlotUnknown:id=" + id;
  const std::string field_err = validate_slot_fields(*slot);
  if (!field_err.empty()) return field_err;
  const std::uint32_t expected =
      checksum_of(slot->version, slot->payload);
  if (slot->checksum != expected)
    return "SaveChecksumMismatch:id=" + id +
           ":stored=" + detail::hex32(slot->checksum) +
           ":computed=" + detail::hex32(expected) +
           ":tampered_or_corrupt=true";
  return "";
}

struct LoadPlan {
  std::string error;
  Slot slot;
  MigrationPath migration;
  bool ok() const { return error.empty(); }
};

// Read gate: slot exists, checksum verifies, and the
// version either is current or has a complete
// recorded migration path. Returns data only; the
// migration transforms themselves run in the runtime
// layer, not here.
inline LoadPlan plan_load(const SavePanel& panel,
                          const std::string& id) {
  LoadPlan plan;
  const std::string verify_err = verify_slot(panel, id);
  if (!verify_err.empty()) {
    plan.error = verify_err;
    return plan;
  }
  plan.slot = *panel.find_slot(id);
  plan.migration = migration_path(panel, plan.slot.version);
  if (!plan.migration.ok()) plan.error = plan.migration.error;
  return plan;
}

// Deleting an occupied slot needs the same explicit
// confirmation as overwriting it.
inline std::string delete_slot(SavePanel* panel,
                               const std::string& id,
                               bool confirm_delete) {
  const Slot* slot = panel->find_slot(id);
  if (slot == nullptr) return "SaveSlotUnknown:id=" + id;
  if (slot->occupied() && !confirm_delete)
    return "SaveSlotDeleteNotConfirmed:id=" + id +
           ":name=" + slot->name +
           ":confirm_delete=false";
  SavePanel next = *panel;
  std::vector<Slot> kept;
  for (const Slot& entry : next.slots)
    if (entry.id != id) kept.push_back(entry);
  next.slots = kept;
  *panel = next;
  return "";
}

inline std::size_t occupied_count(const SavePanel& panel) {
  std::size_t count = 0;
  for (const Slot& slot : panel.slots)
    if (slot.occupied()) ++count;
  return count;
}

// Flushing to real files is outside the data layer
// and is refused by name; payloads stay in memory.
inline std::string flush_to_disk(const SavePanel& panel) {
  return "SaveFileIoRefused:slots=" +
         std::to_string(panel.slots.size()) +
         ":written_to_disk=false:real_file_io="
         "NOT_VERIFIED";
}

inline std::string describe_panel(const SavePanel& panel) {
  return "SavePanel slots=" +
         std::to_string(panel.slots.size()) +
         " occupied=" +
         std::to_string(occupied_count(panel)) +
         " current_version=" +
         std::to_string(kCurrentVersion) +
         " migration_steps=" +
         std::to_string(
             panel.migration_from_versions.size()) +
         " written_to_disk=false"
         " real_window=NOT_VERIFIED"
         " real_file_io=NOT_VERIFIED";
}

}  // namespace wf::editor::save63
