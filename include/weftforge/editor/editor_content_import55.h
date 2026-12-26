#pragma once

// Shuttleforge editor step 5 (fifty-fifth cut, 2026-12-26):
// Content Browser import queue fed by Model Forge pack
// data, data layer. The pack side is the manifest shape
// the advance13 .wmfproj validator produces
// (milestone::validate_wmfproj over a stored-entry ZIP:
// format/schema_version/project_name/content_sha256/
// producer/entry_count/project_bytes, content hash
// verified against project.json); this header consumes
// that manifest data and does not re-parse the container.
// Queue state machine per item: queued -> (step validates
// the manifest) -> ready_to_import | failed, plus
// cancelled from queued and retry from failed with an
// attempt cap. Failure isolation: a bad pack fails its
// own item by name and never blocks or poisons later
// items. Ready means validated + a planned ContentEntry;
// the real importer (unpack/register) does not exist yet,
// so nothing here claims an asset was imported, and
// formal_assets_present must stay 0 -- a manifest
// claiming formal assets is refused, the licence gate is
// untouched. Real .wmfproj files beyond the advance13
// toy-fixture shape and the real window are NOT_VERIFIED.
// Header-only.

#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include "weftforge/editor/editor_shell.h"

namespace wf::editor::import55 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealImportVerified = false;
inline constexpr std::size_t kDefaultQueueCapacity = 64;
inline constexpr std::uint32_t kMaxImportAttempts = 3;
inline const char* kPackFormat = "wmfproj";
inline const char* kPackSchemaVersion = "wmf.project.v1";

// Model Forge pack manifest data (advance13 validation
// output shape). content_hash_verified is earned by the
// container validator, never set by the queue.
struct PackManifest {
  std::string format;           // "wmfproj"
  std::string schema_version;   // "wmf.project.v1"
  std::string project_name;
  std::string content_sha256;   // 64 lowercase hex
  std::string producer_name;    // e.g. WEFT MODEL FORGE
  std::string producer_version;
  std::size_t entry_count = 0;    // >= 2 (manifest+project)
  std::size_t project_bytes = 0;  // project.json size, > 0
  bool content_hash_verified = false;
  std::int64_t formal_assets_present = 0;  // must stay 0
};

inline bool is_sha256_hex(const std::string& s) {
  if (s.size() != 64) return false;
  for (char c : s) {
    const bool ok = (c >= '0' && c <= '9') ||
                    (c >= 'a' && c <= 'f');
    if (!ok) return false;
  }
  return true;
}

// "" when the manifest may proceed to import planning.
inline std::string validate_pack_manifest(
    const PackManifest& m) {
  if (m.formal_assets_present != 0)
    return "ImportPackFormalClaimRefused:formal_assets=" +
           std::to_string(m.formal_assets_present) +
           ":expected=0:licence_gate_untouched";
  if (m.format != kPackFormat)
    return "ImportPackFormatInvalid:format=" + m.format +
           ":expected=" + kPackFormat;
  if (m.schema_version != kPackSchemaVersion)
    return "ImportPackSchemaUnsupported:schema_version=" +
           m.schema_version + ":expected=" + kPackSchemaVersion;
  if (m.project_name.empty() ||
      m.project_name.find('/') != std::string::npos ||
      m.project_name.find('\\') != std::string::npos ||
      m.project_name.find("..") != std::string::npos)
    return "ImportPackProjectNameInvalid:name=" +
           m.project_name;
  if (!is_sha256_hex(m.content_sha256))
    return "ImportPackContentShaInvalid:expected=hex64";
  if (!m.content_hash_verified)
    return "ImportPackHashNotVerified:project=" +
           m.project_name +
           ":run_container_validation_first";
  if (m.producer_name.empty() || m.producer_version.empty())
    return "ImportPackProducerMissing:name=" +
           m.producer_name + ":version=" + m.producer_version;
  if (m.entry_count < 2)
    return "ImportPackEntryCountInvalid:entries=" +
           std::to_string(m.entry_count) +
           ":expected>=2:manifest+project";
  if (m.project_bytes == 0)
    return "ImportPackProjectEmpty:project=" + m.project_name;
  return "";
}

// Project-relative path shape shared with the Content
// Browser (forward slashes, no leading slash, no "..").
inline bool is_relative_path(const std::string& p) {
  return !p.empty() && p.front() != '/' &&
         p.find('\\') == std::string::npos &&
         p.find("..") == std::string::npos;
}
inline bool has_wmfproj_extension(const std::string& p) {
  const std::string lower = shell::lower_ascii(p);
  const std::string ext = ".wmfproj";
  return lower.size() > ext.size() &&
         lower.compare(lower.size() - ext.size(), ext.size(),
                       ext) == 0;
}

enum class ImportState {
  Queued,
  ReadyToImport,  // validated + planned; NOT imported yet
  Failed,
  Cancelled,
};
inline const char* import_state_name(ImportState s) {
  switch (s) {
    case ImportState::Queued: return "queued";
    case ImportState::ReadyToImport: return "ready_to_import";
    case ImportState::Failed: return "failed";
    case ImportState::Cancelled: return "cancelled";
  }
  return "?";
}

struct ImportItem {
  std::uint64_t id = 0;  // queue-assigned, monotonic from 1
  std::string source_path;  // project-relative .wmfproj
  std::string dest_folder;  // project-relative, "" = root
  PackManifest manifest;
  ImportState state = ImportState::Queued;
  std::string error;  // named failure when Failed
  std::uint32_t attempts = 0;
  // Planned browser entry once ReadyToImport. registered
  // stays false: no real importer has run.
  shell::ContentEntry planned_entry;
};

struct EnqueueResult {
  std::string error;  // "" when queued
  std::uint64_t item_id = 0;
  bool ok() const { return error.empty(); }
};
struct StepResult {
  std::string error;  // queue-level refusal (e.g. empty)
  bool processed = false;
  std::uint64_t item_id = 0;
  ImportState state = ImportState::Queued;
  std::string item_error;  // named pack failure, isolated
  bool ok() const { return error.empty(); }
};
struct QueueSummary {
  std::size_t queued = 0;
  std::size_t ready = 0;
  std::size_t failed = 0;
  std::size_t cancelled = 0;
  std::size_t total = 0;
};

// FIFO import queue. Enqueue checks path shape, duplicate
// active source and capacity; manifest validation happens
// at step() so one bad pack fails alone while later items
// still process (failure isolation).
class ImportQueue {
 public:
  explicit ImportQueue(
      std::size_t capacity = kDefaultQueueCapacity)
      : capacity_(capacity) {}

  // Paths already in the Content Browser; a planned dest
  // colliding with one fails its item at step time.
  void set_existing_paths(std::set<std::string> paths) {
    existing_paths_ = std::move(paths);
  }

  EnqueueResult enqueue(const std::string& source_path,
                        const std::string& dest_folder,
                        PackManifest manifest) {
    EnqueueResult out;
    if (!is_relative_path(source_path) ||
        !has_wmfproj_extension(source_path)) {
      out.error = "ImportSourcePathInvalid:path=" + source_path +
                  ":expected=project_relative_wmfproj";
      return out;
    }
    if (!dest_folder.empty() && !is_relative_path(dest_folder)) {
      out.error = "ImportDestFolderInvalid:folder=" +
                  dest_folder;
      return out;
    }
    for (const ImportItem& item : items_) {
      if (item.source_path == source_path &&
          (item.state == ImportState::Queued ||
           item.state == ImportState::ReadyToImport)) {
        out.error = "ImportDuplicateSource:path=" + source_path +
                    ":item=" + std::to_string(item.id) +
                    ":state=" + import_state_name(item.state);
        return out;
      }
    }
    std::size_t active = 0;
    for (const ImportItem& item : items_)
      if (item.state == ImportState::Queued) ++active;
    if (active >= capacity_) {
      out.error = "ImportQueueFull:capacity=" +
                  std::to_string(capacity_) +
                  ":queued=" + std::to_string(active);
      return out;
    }
    ImportItem item;
    item.id = next_id_++;
    item.source_path = source_path;
    item.dest_folder = dest_folder;
    item.manifest = std::move(manifest);
    out.item_id = item.id;
    items_.push_back(std::move(item));
    return out;
  }

  // Process the oldest queued item: validate its manifest
  // and plan its ContentEntry, or fail it alone by name.
  StepResult step() {
    StepResult out;
    ImportItem* item = nullptr;
    for (ImportItem& candidate : items_)
      if (candidate.state == ImportState::Queued) {
        item = &candidate;
        break;
      }
    if (item == nullptr) {
      out.error = "ImportQueueEmpty:no_queued_items";
      return out;
    }
    out.processed = true;
    out.item_id = item->id;
    ++item->attempts;
    std::string error = validate_pack_manifest(item->manifest);
    std::string dest_path;
    if (error.empty()) {
      dest_path = item->dest_folder.empty()
                      ? item->manifest.project_name + ".wmfproj"
                      : item->dest_folder + "/" +
                            item->manifest.project_name +
                            ".wmfproj";
      if (existing_paths_.count(dest_path) != 0)
        error = "ImportDestCollision:path=" + dest_path +
                ":already_in_content_browser";
    }
    if (error.empty()) {
      for (const ImportItem& other : items_) {
        if (other.id != item->id &&
            other.state == ImportState::ReadyToImport &&
            other.planned_entry.path == dest_path) {
          error = "ImportDestCollision:path=" + dest_path +
                  ":item=" + std::to_string(other.id);
          break;
        }
      }
    }
    if (!error.empty()) {
      item->state = ImportState::Failed;
      item->error = error;
      out.state = item->state;
      out.item_error = error;
      return out;
    }
    item->state = ImportState::ReadyToImport;
    item->error.clear();
    item->planned_entry.path = dest_path;
    item->planned_entry.kind = shell::AssetKind2::Other;
    item->planned_entry.size_bytes = item->manifest.project_bytes;
    item->planned_entry.registered = false;
    out.state = item->state;
    return out;
  }

  // Drain up to max_items queued items; failures are
  // counted, never stop the drain. Returns items stepped.
  std::size_t process_all(std::size_t max_items) {
    std::size_t done = 0;
    while (done < max_items) {
      const StepResult r = step();
      if (!r.processed) break;
      ++done;
    }
    return done;
  }

  std::string cancel(std::uint64_t item_id) {
    ImportItem* item = find_mut(item_id);
    if (item == nullptr)
      return "ImportItemMissing:id=" + std::to_string(item_id);
    if (item->state != ImportState::Queued)
      return "ImportCancelNotQueued:id=" +
             std::to_string(item_id) +
             ":state=" + import_state_name(item->state);
    item->state = ImportState::Cancelled;
    return "";
  }

  // Requeue a failed item (e.g. after fixing the pack on
  // disk and refreshing its manifest data). The attempt
  // cap keeps a permanently bad pack from looping.
  std::string retry(std::uint64_t item_id,
                    PackManifest refreshed) {
    ImportItem* item = find_mut(item_id);
    if (item == nullptr)
      return "ImportItemMissing:id=" + std::to_string(item_id);
    if (item->state != ImportState::Failed)
      return "ImportRetryNotFailed:id=" +
             std::to_string(item_id) +
             ":state=" + import_state_name(item->state);
    if (item->attempts >= kMaxImportAttempts)
      return "ImportRetryExhausted:id=" +
             std::to_string(item_id) + ":attempts=" +
             std::to_string(item->attempts) +
             ":max=" + std::to_string(kMaxImportAttempts);
    item->manifest = std::move(refreshed);
    item->state = ImportState::Queued;
    item->error.clear();
    return "";
  }

  // Drop finished items (ready/failed/cancelled) from the
  // queue list; queued items stay. Returns count dropped.
  // Queue housekeeping only -- no files are touched.
  std::size_t clear_finished() {
    std::vector<ImportItem> kept;
    std::size_t dropped = 0;
    for (ImportItem& item : items_) {
      if (item.state == ImportState::Queued)
        kept.push_back(std::move(item));
      else
        ++dropped;
    }
    items_ = std::move(kept);
    return dropped;
  }

  const ImportItem* find(std::uint64_t item_id) const {
    for (const ImportItem& item : items_)
      if (item.id == item_id) return &item;
    return nullptr;
  }
  const std::vector<ImportItem>& items() const { return items_; }
  std::size_t capacity() const { return capacity_; }

  QueueSummary summary() const {
    QueueSummary s;
    s.total = items_.size();
    for (const ImportItem& item : items_) {
      switch (item.state) {
        case ImportState::Queued: ++s.queued; break;
        case ImportState::ReadyToImport: ++s.ready; break;
        case ImportState::Failed: ++s.failed; break;
        case ImportState::Cancelled: ++s.cancelled; break;
      }
    }
    return s;
  }

 private:
  ImportItem* find_mut(std::uint64_t item_id) {
    for (ImportItem& item : items_)
      if (item.id == item_id) return &item;
    return nullptr;
  }
  std::size_t capacity_;
  std::uint64_t next_id_ = 1;
  std::vector<ImportItem> items_;
  std::set<std::string> existing_paths_;
};

inline std::string describe_item(const ImportItem& item) {
  return "ImportItem id=" + std::to_string(item.id) +
         " source=" + item.source_path +
         " state=" + import_state_name(item.state) +
         " attempts=" + std::to_string(item.attempts) +
         " planned=" + item.planned_entry.path +
         " registered=false formal_assets=0"
         " real_import=NOT_VERIFIED real_window=NOT_VERIFIED";
}

}  // namespace wf::editor::import55
