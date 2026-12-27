#pragma once

// Shuttleforge editor, 152nd cut B group
// (2026-12-27): save-slot management upgrade,
// mounted as a section of the existing Save slots
// panel (panels85 draw_save_slots over save63), not
// a new panel: registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas merge
// stays 359 (English section copy, ripple zero
// asserted in tests). editor_app.cpp unchanged.
//
// What this adds over save63 (slot rows with a
// payload checksum, verify and load-plan state):
//   - a slot table with authored metadata per slot:
//     id, display name, kind (manual / auto /
//     quick), occupied and quarantined flags,
//     timestamp, save-format version, declared size
//     versus the actual in-memory payload size,
//     payload checksum (FNV-1a over the payload
//     bytes), thumbnail placeholder name, playtime,
//     chapter and completion (basis points);
//   - an injected clock: the state carries
//     now_unix, authored by the caller. This layer
//     never reads a system clock, so timestamps and
//     slot ages are pure functions of authored data;
//   - corruption diagnostics, not structural
//     invalidity (mixer149 paradigm): duplicate
//     slot ids, checksum mismatch, truncated
//     payload (declared size above actual), size
//     mismatch (declared below actual), version too
//     new / too old against the authored current
//     and minimum-supported versions, missing
//     metadata (empty name, missing thumbnail
//     placeholder, missing chapter, missing or
//     future timestamp, unknown or implausible
//     playtime, completion outside 0..10000), a
//     slot over the authored per-slot size cap,
//     an empty slot still carrying metadata, an
//     occupied slot with an empty payload and a
//     table over its authored capacity. Each is
//     named and can be healed one at a time until
//     summary ok;
//   - a load verdict per slot as a pure function:
//     loadable, or withheld by name (empty,
//     quarantined, unknown, or the first named
//     diagnostic). A corrupted slot is never
//     presented as loadable and no missing bytes,
//     timestamps or playtime are invented: heals
//     that cannot honestly repair (checksum
//     mismatch, truncation, version too new, over
//     the size cap) quarantine the slot instead,
//     and placeholder metadata heals are disclosed
//     as authored placeholders;
//   - every edit transactional: the candidate is
//     validated whole and refused by name if it
//     would create a diagnostic that was not there
//     before; a refusal leaves the state
//     byte-identical (serialize152). Pre-existing
//     diagnostics never block unrelated heals, and
//     releasing a quarantine that would re-expose a
//     diagnostic is refused by that diagnostic's
//     name;
//   - strict serialization round-trip exact
//     (diagnostic states round-trip as
//     diagnostics); malformed header / settings /
//     count / shape / enum / number / range /
//     escape / checksum / missing-end / trailing
//     text is refused by name.
//
// Honest limits: real file IO NOT_DONE (nothing
// here reads or writes a save file; payloads are
// authored in-memory text and serialize152 is
// canonical in-memory text, not a saved format),
// cloud save NOT_DONE (no platform or network
// service is contacted; thumbnail names are
// placeholders, no thumbnail asset is loaded),
// persistence NOT_DONE, real window / real click /
// GPU NOT_VERIFIED. A3 unauthorized, no AiPolicy
// widened, no claim of surpassing UE.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"

namespace wf::editor::saveslot152 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInSavePanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kFileIoDone = false;
inline constexpr bool kCloudSaveDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredSlotsOnly = true;
inline constexpr std::size_t kAppPanelCount152 = 68;
inline constexpr std::size_t kI18nEntryCount152 = 114;
inline constexpr std::size_t kCjkMergeCount152 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxSlots152 = 64;
inline constexpr std::size_t kMaxIdLength152 = 64;
inline constexpr std::size_t kMaxTextLength152 = 128;
inline constexpr std::size_t kMaxPayloadBytes152 = 65536;
inline constexpr std::int64_t kMaxTimestamp152 =
    4102444800LL;  // 2100-01-01 UTC, authored bound
inline constexpr std::int64_t kFutureSkewSeconds152 = 300;
inline constexpr std::int64_t kMaxPlaytimeSeconds152 =
    315576000LL;  // ten years, plausibility bound
inline constexpr std::uint64_t kMaxDeclaredBytes152 =
    1099511627776ULL;  // 1 TiB authored bound
inline constexpr std::uint64_t kMinSlotCapBytes152 = 1024;
inline constexpr std::uint64_t kMaxSlotCapBytes152 =
    2147483648ULL;
inline constexpr int kMaxVersion152 = 9999;

enum class SlotKind152 { Manual, Auto, Quick };

inline const char* slot_kind_name152(SlotKind152 kind) {
  switch (kind) {
    case SlotKind152::Manual: return "manual";
    case SlotKind152::Auto: return "auto";
    case SlotKind152::Quick: return "quick";
  }
  return "manual";
}

enum class DiagnosticKind152 {
  DuplicateSlotId,
  ChecksumMismatch,
  TruncatedPayload,
  SizeMismatch,
  VersionTooNew,
  VersionTooOld,
  EmptySlotName,
  MissingThumbnail,
  MissingChapter,
  MissingTimestamp,
  TimestampInFuture,
  InvalidPlaytime,
  InvalidCompletion,
  SlotOverSizeCap,
  EmptySlotWithMetadata,
  OccupiedSlotEmptyPayload,
  CapacityExceeded,
};

inline const char* diagnostic_kind_name152(
    DiagnosticKind152 kind) {
  switch (kind) {
    case DiagnosticKind152::DuplicateSlotId:
      return "DuplicateSlotId";
    case DiagnosticKind152::ChecksumMismatch:
      return "ChecksumMismatch";
    case DiagnosticKind152::TruncatedPayload:
      return "TruncatedPayload";
    case DiagnosticKind152::SizeMismatch:
      return "SizeMismatch";
    case DiagnosticKind152::VersionTooNew:
      return "VersionTooNew";
    case DiagnosticKind152::VersionTooOld:
      return "VersionTooOld";
    case DiagnosticKind152::EmptySlotName:
      return "EmptySlotName";
    case DiagnosticKind152::MissingThumbnail:
      return "MissingThumbnail";
    case DiagnosticKind152::MissingChapter:
      return "MissingChapter";
    case DiagnosticKind152::MissingTimestamp:
      return "MissingTimestamp";
    case DiagnosticKind152::TimestampInFuture:
      return "TimestampInFuture";
    case DiagnosticKind152::InvalidPlaytime:
      return "InvalidPlaytime";
    case DiagnosticKind152::InvalidCompletion:
      return "InvalidCompletion";
    case DiagnosticKind152::SlotOverSizeCap:
      return "SlotOverSizeCap";
    case DiagnosticKind152::EmptySlotWithMetadata:
      return "EmptySlotWithMetadata";
    case DiagnosticKind152::OccupiedSlotEmptyPayload:
      return "OccupiedSlotEmptyPayload";
    case DiagnosticKind152::CapacityExceeded:
      return "CapacityExceeded";
  }
  return "UnknownDiagnostic";
}

namespace detail {
inline std::string err152(const char* name,
                          const std::string& ctx) {
  return std::string("SaveSlot152") + name + ":" + ctx;
}
// Slot id: [a-z][a-z0-9_]* within the length cap.
inline bool valid_id152(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength152)
    return false;
  if (id.front() < 'a' || id.front() > 'z') return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '_';
    if (!ok) return false;
  }
  return true;
}
// Thumbnail placeholder name: path-like segments of
// [a-z0-9_-] joined by '/', no empty segment and no
// ".." (it names a placeholder, never a file that
// is loaded here).
inline bool valid_thumbnail152(const std::string& name) {
  if (name.empty() || name.size() > kMaxIdLength152)
    return false;
  std::size_t begin = 0;
  while (begin <= name.size()) {
    const std::size_t slash = name.find('/', begin);
    const std::size_t end =
        slash == std::string::npos ? name.size() : slash;
    if (end == begin) return false;
    if (name.compare(begin, end - begin, "..") == 0)
      return false;
    for (std::size_t i = begin; i < end; ++i) {
      const char c = name[i];
      const bool ok = (c >= 'a' && c <= 'z') ||
                      (c >= '0' && c <= '9') || c == '_' ||
                      c == '-';
      if (!ok) return false;
    }
    if (slash == std::string::npos) break;
    begin = slash + 1;
  }
  return true;
}
// Chapter tag: [a-z0-9_-]+ within the length cap.
inline bool valid_chapter152(const std::string& chapter) {
  if (chapter.empty() || chapter.size() > kMaxIdLength152)
    return false;
  for (char c : chapter) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-';
    if (!ok) return false;
  }
  return true;
}
inline bool blank152(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free152(const std::string& text) {
  for (char c : text) {
    const unsigned char byte =
        static_cast<unsigned char>(c);
    if (byte < 0x20 || byte == 0x7f) return false;
  }
  return true;
}
inline std::string hex32_152(std::uint32_t value) {
  char buf[16];
  std::snprintf(buf, sizeof(buf), "%08x", value);
  return buf;
}
}  // namespace detail

// Payload checksum: FNV-1a 32 over the payload
// bytes only. Metadata edits never change it; a
// payload edit recomputes it in the same
// transaction.
inline std::uint32_t compute_checksum152(
    const std::string& payload) {
  std::uint32_t hash = 2166136261u;
  for (char c : payload) {
    hash ^= static_cast<unsigned char>(c);
    hash *= 16777619u;
  }
  return hash;
}

// "1h01m01s" / "2m05s" / "45s"; unknown playtime
// (-1) is named, never shown as zero.
inline std::string format_playtime152(
    std::int64_t playtime_seconds) {
  if (playtime_seconds < 0) return "unknown";
  const std::int64_t hours = playtime_seconds / 3600;
  const std::int64_t minutes =
      (playtime_seconds % 3600) / 60;
  const std::int64_t seconds = playtime_seconds % 60;
  char buf[48];
  if (hours > 0) {
    std::snprintf(buf, sizeof(buf), "%lldh%02lldm%02llds",
                  static_cast<long long>(hours),
                  static_cast<long long>(minutes),
                  static_cast<long long>(seconds));
  } else if (minutes > 0) {
    std::snprintf(buf, sizeof(buf), "%lldm%02llds",
                  static_cast<long long>(minutes),
                  static_cast<long long>(seconds));
  } else {
    std::snprintf(buf, sizeof(buf), "%llds",
                  static_cast<long long>(seconds));
  }
  return buf;
}

// ---- Model -----------------------------------------
struct Slot152 {
  std::string id;
  std::string name;
  SlotKind152 kind = SlotKind152::Manual;
  bool occupied = false;
  // Quarantined slots stay listed with their
  // metadata, but their load verdict is withheld
  // and per-slot diagnostics are suppressed (the
  // corruption is contained, not repaired away).
  bool quarantined = false;
  std::int64_t timestamp_unix = 0;  // 0 = missing
  int version = 0;                  // 0 = missing/old
  std::uint64_t declared_size_bytes = 0;
  std::string payload;  // authored in-memory bytes
  std::uint32_t checksum = 0;
  std::string thumbnail;  // placeholder name only
  std::int64_t playtime_seconds = -1;  // -1 = unknown
  std::string chapter;
  int completion_bp = -1;  // -1 = unknown, else 0..10000
  bool operator==(const Slot152& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           occupied == o.occupied &&
           quarantined == o.quarantined &&
           timestamp_unix == o.timestamp_unix &&
           version == o.version &&
           declared_size_bytes == o.declared_size_bytes &&
           payload == o.payload && checksum == o.checksum &&
           thumbnail == o.thumbnail &&
           playtime_seconds == o.playtime_seconds &&
           chapter == o.chapter &&
           completion_bp == o.completion_bp;
  }
};

struct State152 {
  std::size_t capacity = 8;
  int current_version = 3;
  int min_supported_version = 2;
  std::uint64_t max_slot_bytes = 1048576;
  // Injected clock: authored by the caller, never
  // read from the system by this layer.
  std::int64_t now_unix = 1700000000;
  std::vector<Slot152> slots;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateSlotId diagnostic, never silently used.
  const Slot152* find_slot(const std::string& id) const {
    for (const Slot152& slot : slots)
      if (slot.id == id) return &slot;
    return nullptr;
  }
  bool operator==(const State152& o) const {
    return capacity == o.capacity &&
           current_version == o.current_version &&
           min_supported_version ==
               o.min_supported_version &&
           max_slot_bytes == o.max_slot_bytes &&
           now_unix == o.now_unix && slots == o.slots &&
           authored_only == o.authored_only;
  }
};

inline State152 make_default_state152() {
  return State152();
}

// A consistent occupied slot: declared size and
// checksum computed from the payload, version and
// timestamp taken from the authored settings and
// injected clock passed in. Nothing is read from a
// disk or a system clock.
inline Slot152 make_slot152(const std::string& id,
                            const std::string& name,
                            const std::string& payload,
                            std::int64_t timestamp_unix,
                            int version,
                            const std::string& chapter,
                            std::int64_t playtime_seconds,
                            int completion_bp) {
  Slot152 slot;
  slot.id = id;
  slot.name = name;
  slot.occupied = true;
  slot.timestamp_unix = timestamp_unix;
  slot.version = version;
  slot.declared_size_bytes = payload.size();
  slot.payload = payload;
  slot.checksum = compute_checksum152(payload);
  slot.thumbnail = "thumb_" + id;
  slot.playtime_seconds = playtime_seconds;
  slot.chapter = chapter;
  slot.completion_bp = completion_bp;
  return slot;
}

// A canonical empty slot: no metadata at all.
inline Slot152 make_empty_slot152(const std::string& id) {
  Slot152 slot;
  slot.id = id;
  return slot;
}

// Structural validation only. Duplicate ids,
// checksum / size / version / metadata defects and
// friends are diagnostics (below), not structural
// invalidity, so a diagnostic state still validates
// and round-trips.
inline std::string validate_state152(const State152& state) {
  if (!state.authored_only)
    return detail::err152("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxSlots152)
    return detail::err152(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.current_version < 1 ||
      state.current_version > kMaxVersion152)
    return detail::err152(
        "CurrentVersionInvalid",
        "current_version=" +
            std::to_string(state.current_version));
  if (state.min_supported_version < 1 ||
      state.min_supported_version >
          state.current_version)
    return detail::err152(
        "MinSupportedVersionInvalid",
        "min_supported_version=" +
            std::to_string(state.min_supported_version) +
            ":current_version=" +
            std::to_string(state.current_version));
  if (state.max_slot_bytes < kMinSlotCapBytes152 ||
      state.max_slot_bytes > kMaxSlotCapBytes152)
    return detail::err152(
        "MaxSlotBytesInvalid",
        "max_slot_bytes=" +
            std::to_string(state.max_slot_bytes));
  if (state.now_unix < 0 ||
      state.now_unix > kMaxTimestamp152)
    return detail::err152(
        "NowInvalid",
        "now_unix=" + std::to_string(state.now_unix));
  if (state.slots.size() > kMaxSlots152)
    return detail::err152(
        "SlotCountOverCap",
        "count=" + std::to_string(state.slots.size()));
  for (const Slot152& slot : state.slots) {
    if (!detail::valid_id152(slot.id))
      return detail::err152("SlotIdInvalid",
                            "id=" + slot.id);
    if (slot.name.size() > kMaxTextLength152 ||
        !detail::control_free152(slot.name))
      return detail::err152("SlotNameInvalid",
                            "id=" + slot.id);
    if (slot.timestamp_unix < 0 ||
        slot.timestamp_unix > kMaxTimestamp152)
      return detail::err152(
          "TimestampInvalid",
          "id=" + slot.id + ":timestamp_unix=" +
              std::to_string(slot.timestamp_unix));
    if (slot.version < 0 || slot.version > kMaxVersion152)
      return detail::err152(
          "VersionInvalid",
          "id=" + slot.id +
              ":version=" + std::to_string(slot.version));
    if (slot.declared_size_bytes > kMaxDeclaredBytes152)
      return detail::err152(
          "DeclaredSizeInvalid",
          "id=" + slot.id + ":declared_size_bytes=" +
              std::to_string(slot.declared_size_bytes));
    if (slot.payload.size() > kMaxPayloadBytes152)
      return detail::err152(
          "PayloadOverCap",
          "id=" + slot.id + ":payload_bytes=" +
              std::to_string(slot.payload.size()));
    if (!slot.thumbnail.empty() &&
        !detail::valid_thumbnail152(slot.thumbnail))
      return detail::err152("ThumbnailInvalid",
                            "id=" + slot.id +
                                ":thumbnail=" +
                                slot.thumbnail);
    if (slot.playtime_seconds < -1 ||
        slot.playtime_seconds > 1000000000000LL)
      return detail::err152(
          "PlaytimeInvalid",
          "id=" + slot.id + ":playtime_seconds=" +
              std::to_string(slot.playtime_seconds));
    if (!slot.chapter.empty() &&
        !detail::valid_chapter152(slot.chapter))
      return detail::err152("ChapterInvalid",
                            "id=" + slot.id +
                                ":chapter=" + slot.chapter);
    if (slot.completion_bp < -100000 ||
        slot.completion_bp > 100000)
      return detail::err152(
          "CompletionInvalid",
          "id=" + slot.id + ":completion_bp=" +
              std::to_string(slot.completion_bp));
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic152 {
  DiagnosticKind152 kind =
      DiagnosticKind152::DuplicateSlotId;
  std::string subject;    // slot id (or "table")
  std::string reference;  // defect field / value named
  std::size_t index = 0;  // slot row index
  std::string detail;     // full named line
};

namespace detail {
inline Diagnostic152 make_diagnostic152(
    DiagnosticKind152 kind, const std::string& subject,
    const std::string& reference, std::size_t index,
    const std::string& extra) {
  Diagnostic152 diagnostic;
  diagnostic.kind = kind;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.detail =
      err152(diagnostic_kind_name152(kind),
             "slot=" + subject +
                 (reference.empty()
                      ? std::string()
                      : ":field=" + reference) +
                 (extra.empty() ? std::string()
                                : ":" + extra));
  return diagnostic;
}
inline bool empty_slot_canonical152(const Slot152& slot) {
  return !slot.occupied && !slot.quarantined &&
         slot.name.empty() && slot.timestamp_unix == 0 &&
         slot.version == 0 &&
         slot.declared_size_bytes == 0 &&
         slot.payload.empty() && slot.checksum == 0 &&
         slot.thumbnail.empty() &&
         slot.playtime_seconds == -1 &&
         slot.chapter.empty() && slot.completion_bp == -1;
}
}  // namespace detail

inline std::vector<Diagnostic152> diagnostics152(
    const State152& state) {
  std::vector<Diagnostic152> out;
  if (state.slots.size() > state.capacity) {
    out.push_back(detail::make_diagnostic152(
        DiagnosticKind152::CapacityExceeded, "table",
        "capacity", state.slots.size(),
        "slots=" + std::to_string(state.slots.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.slots.size(); ++i) {
    const Slot152& slot = state.slots[i];
    if (!seen.insert(slot.id).second) {
      out.push_back(detail::make_diagnostic152(
          DiagnosticKind152::DuplicateSlotId, slot.id, "id",
          i, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (slot.quarantined)
      continue;  // contained; verdict withheld instead
    if (!slot.occupied) {
      if (!detail::empty_slot_canonical152(slot)) {
        out.push_back(detail::make_diagnostic152(
            DiagnosticKind152::EmptySlotWithMetadata,
            slot.id, "occupied", i,
            "payload_bytes=" +
                std::to_string(slot.payload.size())));
      }
      continue;
    }
    if (slot.payload.empty()) {
      out.push_back(detail::make_diagnostic152(
          DiagnosticKind152::OccupiedSlotEmptyPayload,
          slot.id, "payload", i, "occupied=true"));
    } else {
      const std::uint32_t computed =
          compute_checksum152(slot.payload);
      if (computed != slot.checksum) {
        out.push_back(detail::make_diagnostic152(
            DiagnosticKind152::ChecksumMismatch, slot.id,
            "checksum", i,
            "stored=0x" + detail::hex32_152(slot.checksum) +
                ":computed=0x" +
                detail::hex32_152(computed)));
      }
      if (slot.declared_size_bytes > slot.payload.size()) {
        out.push_back(detail::make_diagnostic152(
            DiagnosticKind152::TruncatedPayload, slot.id,
            "declared_size_bytes", i,
            "declared=" +
                std::to_string(slot.declared_size_bytes) +
                ":actual=" +
                std::to_string(slot.payload.size()) +
                ":missing=" +
                std::to_string(slot.declared_size_bytes -
                               slot.payload.size())));
      } else if (slot.declared_size_bytes <
                 slot.payload.size()) {
        out.push_back(detail::make_diagnostic152(
            DiagnosticKind152::SizeMismatch, slot.id,
            "declared_size_bytes", i,
            "declared=" +
                std::to_string(slot.declared_size_bytes) +
                ":actual=" +
                std::to_string(slot.payload.size())));
      }
      if (slot.payload.size() > state.max_slot_bytes) {
        out.push_back(detail::make_diagnostic152(
            DiagnosticKind152::SlotOverSizeCap, slot.id,
            "payload", i,
            "payload_bytes=" +
                std::to_string(slot.payload.size()) +
                ":max_slot_bytes=" +
                std::to_string(state.max_slot_bytes)));
      }
    }
    if (slot.version > state.current_version) {
      out.push_back(detail::make_diagnostic152(
          DiagnosticKind152::VersionTooNew, slot.id,
          "version", i,
          "version=" + std::to_string(slot.version) +
              ":current_version=" +
              std::to_string(state.current_version)));
    } else if (slot.version <
               state.min_supported_version) {
      out.push_back(detail::make_diagnostic152(
          DiagnosticKind152::VersionTooOld, slot.id,
          "version", i,
          "version=" + std::to_string(slot.version) +
              ":min_supported_version=" +
              std::to_string(state.min_supported_version)));
    }
    if (detail::blank152(slot.name)) {
      out.push_back(detail::make_diagnostic152(
          DiagnosticKind152::EmptySlotName, slot.id, "name",
          i, "name=empty"));
    }
    if (slot.thumbnail.empty()) {
      out.push_back(detail::make_diagnostic152(
          DiagnosticKind152::MissingThumbnail, slot.id,
          "thumbnail", i, "thumbnail=missing"));
    }
    if (slot.chapter.empty()) {
      out.push_back(detail::make_diagnostic152(
          DiagnosticKind152::MissingChapter, slot.id,
          "chapter", i, "chapter=missing"));
    }
    if (slot.timestamp_unix == 0) {
      out.push_back(detail::make_diagnostic152(
          DiagnosticKind152::MissingTimestamp, slot.id,
          "timestamp_unix", i, "timestamp_unix=0"));
    } else if (slot.timestamp_unix >
               state.now_unix + kFutureSkewSeconds152) {
      out.push_back(detail::make_diagnostic152(
          DiagnosticKind152::TimestampInFuture, slot.id,
          "timestamp_unix", i,
          "timestamp_unix=" +
              std::to_string(slot.timestamp_unix) +
              ":now_unix=" + std::to_string(state.now_unix)));
    }
    if (slot.playtime_seconds < 0 ||
        slot.playtime_seconds > kMaxPlaytimeSeconds152) {
      out.push_back(detail::make_diagnostic152(
          DiagnosticKind152::InvalidPlaytime, slot.id,
          "playtime_seconds", i,
          "playtime_seconds=" +
              std::to_string(slot.playtime_seconds)));
    }
    if (slot.completion_bp < 0 ||
        slot.completion_bp > 10000) {
      out.push_back(detail::make_diagnostic152(
          DiagnosticKind152::InvalidCompletion, slot.id,
          "completion_bp", i,
          "completion_bp=" +
              std::to_string(slot.completion_bp)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count152(
    const State152& state) {
  return diagnostics152(state).size();
}

// ---- Load verdict ----------------------------------
// Pure function over authored data. A corrupted,
// empty, quarantined or unknown slot withholds its
// verdict by name; it is never shown as loadable.
struct LoadVerdict152 {
  std::string slot_id;
  bool loadable = false;
  bool withheld = true;
  std::string status;  // "loadable" or named withheld
};

inline LoadVerdict152 evaluate_load152(
    const State152& state, const std::string& slot_id) {
  LoadVerdict152 verdict;
  verdict.slot_id = slot_id;
  const Slot152* slot = state.find_slot(slot_id);
  if (slot == nullptr) {
    verdict.status = detail::err152(
        "LoadWithheld", "slot=" + slot_id +
                            ":reason=UnknownSlot");
    return verdict;
  }
  if (slot->quarantined) {
    verdict.status = detail::err152(
        "LoadWithheld",
        "slot=" + slot_id + ":reason=Quarantined");
    return verdict;
  }
  if (!slot->occupied) {
    verdict.status = detail::err152(
        "LoadWithheld",
        "slot=" + slot_id + ":reason=EmptySlot");
    return verdict;
  }
  for (const Diagnostic152& diagnostic :
       diagnostics152(state)) {
    if (diagnostic.subject == slot_id) {
      verdict.status = detail::err152(
          "LoadWithheld",
          "slot=" + slot_id + ":reason=" +
              diagnostic_kind_name152(diagnostic.kind));
      return verdict;
    }
  }
  verdict.loadable = true;
  verdict.withheld = false;
  verdict.status = "loadable";
  return verdict;
}

inline std::vector<LoadVerdict152> load_rows152(
    const State152& state) {
  std::vector<LoadVerdict152> rows;
  std::set<std::string> seen;
  for (const Slot152& slot : state.slots) {
    if (!seen.insert(slot.id).second) continue;
    rows.push_back(evaluate_load152(state, slot.id));
  }
  return rows;
}

// ---- Rows and summary ------------------------------
struct SlotRow152 {
  std::string id;
  std::string name;
  std::string kind;
  bool occupied = false;
  bool quarantined = false;
  std::int64_t timestamp_unix = 0;
  bool age_known = false;
  std::int64_t age_seconds = 0;
  int version = 0;
  std::uint64_t declared_size_bytes = 0;
  std::size_t actual_size_bytes = 0;
  bool checksum_ok = false;
  std::string thumbnail;
  std::int64_t playtime_seconds = -1;
  std::string playtime_text;
  std::string chapter;
  int completion_bp = -1;
  LoadVerdict152 verdict;
  std::string status;  // ok / empty / quarantined / diag
};

inline std::vector<SlotRow152> slot_rows152(
    const State152& state) {
  const std::vector<Diagnostic152> diagnostics =
      diagnostics152(state);
  std::vector<SlotRow152> rows;
  for (const Slot152& slot : state.slots) {
    SlotRow152 row;
    row.id = slot.id;
    row.name = slot.name;
    row.kind = slot_kind_name152(slot.kind);
    row.occupied = slot.occupied;
    row.quarantined = slot.quarantined;
    row.timestamp_unix = slot.timestamp_unix;
    row.age_known =
        slot.occupied && slot.timestamp_unix > 0 &&
        slot.timestamp_unix <=
            state.now_unix + kFutureSkewSeconds152;
    row.age_seconds =
        row.age_known
            ? std::max<std::int64_t>(
                  0, state.now_unix - slot.timestamp_unix)
            : 0;
    row.version = slot.version;
    row.declared_size_bytes = slot.declared_size_bytes;
    row.actual_size_bytes = slot.payload.size();
    row.checksum_ok =
        slot.occupied && !slot.payload.empty() &&
        compute_checksum152(slot.payload) == slot.checksum;
    row.thumbnail = slot.thumbnail;
    row.playtime_seconds = slot.playtime_seconds;
    row.playtime_text =
        format_playtime152(slot.playtime_seconds);
    row.chapter = slot.chapter;
    row.completion_bp = slot.completion_bp;
    row.verdict = evaluate_load152(state, slot.id);
    if (slot.quarantined) {
      row.status = "quarantined";
    } else if (!slot.occupied) {
      row.status = "empty";
    } else {
      row.status = "ok";
      for (const Diagnostic152& diagnostic : diagnostics) {
        if (diagnostic.subject == slot.id) {
          row.status =
              diagnostic_kind_name152(diagnostic.kind);
          break;
        }
      }
    }
    rows.push_back(row);
  }
  return rows;
}

struct Summary152 {
  std::size_t slot_count = 0;
  std::size_t distinct_count = 0;
  std::size_t occupied_count = 0;
  std::size_t empty_count = 0;
  std::size_t quarantined_count = 0;
  std::size_t loadable_count = 0;
  std::size_t withheld_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t checksum_count = 0;
  std::size_t size_count = 0;
  std::size_t version_count = 0;
  std::size_t metadata_count = 0;
  std::uint64_t total_payload_bytes = 0;
  std::int64_t total_playtime_seconds = 0;
  std::int64_t newest_timestamp_unix = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary152 summary152(const State152& state) {
  Summary152 summary;
  summary.slot_count = state.slots.size();
  std::set<std::string> seen;
  for (const Slot152& slot : state.slots) {
    if (seen.insert(slot.id).second)
      ++summary.distinct_count;
    if (slot.occupied) {
      ++summary.occupied_count;
      summary.total_payload_bytes += slot.payload.size();
      if (slot.playtime_seconds > 0)
        summary.total_playtime_seconds +=
            slot.playtime_seconds;
      summary.newest_timestamp_unix = std::max(
          summary.newest_timestamp_unix, slot.timestamp_unix);
    } else {
      ++summary.empty_count;
    }
    if (slot.quarantined) ++summary.quarantined_count;
  }
  for (const LoadVerdict152& verdict : load_rows152(state)) {
    if (verdict.loadable) {
      ++summary.loadable_count;
    } else {
      ++summary.withheld_count;
    }
  }
  const std::vector<Diagnostic152> diagnostics =
      diagnostics152(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic152& diagnostic : diagnostics) {
    switch (diagnostic.kind) {
      case DiagnosticKind152::ChecksumMismatch:
        ++summary.checksum_count;
        break;
      case DiagnosticKind152::TruncatedPayload:
      case DiagnosticKind152::SizeMismatch:
      case DiagnosticKind152::SlotOverSizeCap:
        ++summary.size_count;
        break;
      case DiagnosticKind152::VersionTooNew:
      case DiagnosticKind152::VersionTooOld:
        ++summary.version_count;
        break;
      case DiagnosticKind152::EmptySlotName:
      case DiagnosticKind152::MissingThumbnail:
      case DiagnosticKind152::MissingChapter:
      case DiagnosticKind152::MissingTimestamp:
      case DiagnosticKind152::TimestampInFuture:
      case DiagnosticKind152::InvalidPlaytime:
      case DiagnosticKind152::InvalidCompletion:
        ++summary.metadata_count;
        break;
      default:
        break;
    }
  }
  summary.status =
      diagnostics.empty() ? "ok" : "diagnostics";
  return summary;
}

// ---- Authored demo ---------------------------------
// Nine rows / eight distinct ids, exactly six
// diagnostics: slot_03 checksum mismatch (payload
// tampered after the checksum was taken), slot_04
// truncated (declared size above the actual
// payload; its checksum matches the bytes that
// remain), slot_05 version too new, slot_06 version
// too old, slot_07 missing thumbnail placeholder,
// and a duplicate slot_01 row. slot_01 / slot_02
// are loadable, slot_08 is a canonical empty slot.
// Healing quarantines slot_03 / slot_04 / slot_05
// (contained, not repaired away), migrates the
// slot_06 version stamp, authors a disclosed
// thumbnail placeholder for slot_07 and drops the
// duplicate: summary ok, four loadable, three
// quarantined, one empty.
inline State152 make_demo_state152() {
  State152 state;
  state.capacity = 10;
  state.current_version = 3;
  state.min_supported_version = 2;
  state.max_slot_bytes = 1048576;
  state.now_unix = 1700000000;
  Slot152 slot01 = make_slot152(
      "slot_01", "Harbor dawn",
      "authored-payload-harbor-dawn-v3",
      state.now_unix - 3600, 3, "chapter_03", 3661, 4200);
  Slot152 slot02 = make_slot152(
      "slot_02", "Autosave ridge",
      "authored-payload-autosave-ridge-v3",
      state.now_unix - 600, 3, "chapter_03", 3720, 4350);
  slot02.kind = SlotKind152::Auto;
  Slot152 slot03 = make_slot152(
      "slot_03", "Tampered cellar",
      "authored-payload-cellar-v3",
      state.now_unix - 7200, 3, "chapter_02", 5400, 6100);
  slot03.payload = "authored-payload-cellar-v3-TAMPERED";
  slot03.declared_size_bytes = slot03.payload.size();
  // checksum deliberately left stale: mismatch.
  Slot152 slot04 = make_slot152(
      "slot_04", "Truncated ferry",
      "authored-payload-ferry-partial",
      state.now_unix - 86400, 3, "chapter_04", 7200, 7000);
  slot04.declared_size_bytes =
      slot04.payload.size() + 512;
  // checksum matches the remaining bytes: only the
  // truncation is diagnosed.
  Slot152 slot05 = make_slot152(
      "slot_05", "Future build save",
      "authored-payload-future-v7",
      state.now_unix - 1800, 7, "chapter_05", 900, 1000);
  Slot152 slot06 = make_slot152(
      "slot_06", "Legacy harbor",
      "authored-payload-legacy-v1",
      state.now_unix - 604800, 1, "chapter_01", 1800, 1500);
  Slot152 slot07 = make_slot152(
      "slot_07", "No thumbnail yet",
      "authored-payload-meadow-v3",
      state.now_unix - 1200, 3, "chapter_03", 2400, 3800);
  slot07.thumbnail.clear();
  Slot152 slot08 = make_empty_slot152("slot_08");
  state.slots.push_back(slot01);
  state.slots.push_back(slot02);
  state.slots.push_back(slot03);
  state.slots.push_back(slot04);
  state.slots.push_back(slot05);
  state.slots.push_back(slot06);
  state.slots.push_back(slot07);
  state.slots.push_back(slot08);
  state.slots.push_back(slot01);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte152(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text152(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte =
        static_cast<unsigned char>(c);
    if (safe_byte152(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text152(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte152(static_cast<unsigned char>(c)))
        return false;
      decoded += c;
      ++i;
      continue;
    }
    if (i + 2 >= encoded.size()) return false;
    const auto hex_value = [](char h) -> int {
      if (h >= '0' && h <= '9') return h - '0';
      if (h >= 'A' && h <= 'F') return h - 'A' + 10;
      return -1;  // lowercase escape: non-canonical
    };
    const int hi = hex_value(encoded[i + 1]);
    const int lo = hex_value(encoded[i + 2]);
    if (hi < 0 || lo < 0) return false;
    const unsigned char byte =
        static_cast<unsigned char>(hi * 16 + lo);
    if (safe_byte152(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines152(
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
inline std::vector<std::string> split_fields152(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t begin = 0;
  while (begin <= line.size()) {
    const std::size_t space = line.find(' ', begin);
    if (space == std::string::npos) {
      fields.push_back(line.substr(begin));
      break;
    }
    fields.push_back(line.substr(begin, space - begin));
    begin = space + 1;
  }
  return fields;
}
inline bool field_value152(
    const std::vector<std::string>& fields, std::size_t at,
    const char* key, std::string* value) {
  if (at >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[at].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[at].substr(prefix.size());
  return true;
}
// Canonical unsigned decimal: no sign, no leading
// zeros, bounded digits.
inline bool parse_u64_152(const std::string& text,
                          std::uint64_t* out) {
  if (text.empty() || text.size() > 19) return false;
  std::uint64_t value = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    value = value * 10 + static_cast<std::uint64_t>(c - '0');
  }
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_i64_152(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_152(text.substr(negative ? 1 : 0),
                     &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag152(const std::string& text,
                          bool* out) {
  if (text == "0") {
    *out = false;
    return true;
  }
  if (text == "1") {
    *out = true;
    return true;
  }
  return false;
}
inline bool parse_checksum152(const std::string& text,
                              std::uint32_t* out) {
  if (text.size() != 8) return false;
  std::uint32_t value = 0;
  for (char c : text) {
    value <<= 4;
    if (c >= '0' && c <= '9') {
      value |= static_cast<std::uint32_t>(c - '0');
    } else if (c >= 'a' && c <= 'f') {
      value |= static_cast<std::uint32_t>(c - 'a' + 10);
    } else {
      return false;  // uppercase: non-canonical
    }
  }
  if (hex32_152(value) != text) return false;
  *out = value;
  return true;
}
inline std::string malformed152(const std::string& where) {
  return err152("Malformed", where);
}
inline bool kind_from152(const std::string& name,
                         SlotKind152* out) {
  if (name == "manual") {
    *out = SlotKind152::Manual;
    return true;
  }
  if (name == "auto") {
    *out = SlotKind152::Auto;
    return true;
  }
  if (name == "quick") {
    *out = SlotKind152::Quick;
    return true;
  }
  return false;
}
}  // namespace detail

inline std::string serialize152(const State152& state) {
  std::string out = "weftforge-saveslot152 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " current_version=" +
         std::to_string(state.current_version);
  out += " min_supported_version=" +
         std::to_string(state.min_supported_version);
  out += " max_slot_bytes=" +
         std::to_string(state.max_slot_bytes);
  out += " now_unix=" + std::to_string(state.now_unix);
  out += "\n";
  out += "slots count=" + std::to_string(state.slots.size()) +
         "\n";
  for (const Slot152& slot : state.slots) {
    out += "slot id=" + slot.id;
    out += " name=" + detail::encode_text152(slot.name);
    out += " kind=";
    out += slot_kind_name152(slot.kind);
    out += slot.occupied ? " occupied=1" : " occupied=0";
    out += slot.quarantined ? " quarantined=1"
                             : " quarantined=0";
    out += " timestamp_unix=" +
           std::to_string(slot.timestamp_unix);
    out += " version=" + std::to_string(slot.version);
    out += " declared_size_bytes=" +
           std::to_string(slot.declared_size_bytes);
    out += " checksum=" + detail::hex32_152(slot.checksum);
    out += " thumbnail=" +
           detail::encode_text152(slot.thumbnail);
    out += " playtime_seconds=" +
           std::to_string(slot.playtime_seconds);
    out += " chapter=" + detail::encode_text152(slot.chapter);
    out += " completion_bp=" +
           std::to_string(slot.completion_bp);
    out += " payload=" + detail::encode_text152(slot.payload);
    out += "\n";
  }
  out += "end\n";
  return out;
}

// Strict parse: any defect is a named refusal and
// the target stays byte-identical. Diagnostic
// states (duplicate ids, checksum / size / version
// / metadata defects) round-trip as diagnostics.
inline std::string deserialize152(const std::string& text,
                                  State152* target) {
  if (target == nullptr)
    return detail::err152("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines152(text);
  std::size_t at = 0;
  const auto next = [&lines, &at]() -> std::string {
    return at < lines.size() ? lines[at++] : std::string();
  };
  if (next() != "weftforge-saveslot152 1")
    return detail::malformed152("header");
  State152 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields152(next());
    std::string authored;
    std::string capacity;
    std::string current;
    std::string minimum;
    std::string max_bytes;
    std::string now;
    if (fields.size() != 7 || fields[0] != "settings" ||
        !detail::field_value152(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value152(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value152(fields, 3, "current_version",
                                &current) ||
        !detail::field_value152(
            fields, 4, "min_supported_version", &minimum) ||
        !detail::field_value152(fields, 5, "max_slot_bytes",
                                &max_bytes) ||
        !detail::field_value152(fields, 6, "now_unix", &now))
      return detail::malformed152("settings");
    bool authored_only = false;
    if (!detail::parse_flag152(authored, &authored_only))
      return detail::malformed152("settings_authored_only");
    if (!authored_only)
      return detail::err152("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_152(capacity, &parsed) ||
        parsed > kMaxSlots152)
      return detail::malformed152("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    std::int64_t signed_parsed = 0;
    if (!detail::parse_i64_152(current, &signed_parsed) ||
        signed_parsed < -100000 || signed_parsed > 100000)
      return detail::malformed152("settings_current_version");
    candidate.current_version =
        static_cast<int>(signed_parsed);
    if (!detail::parse_i64_152(minimum, &signed_parsed) ||
        signed_parsed < -100000 || signed_parsed > 100000)
      return detail::malformed152(
          "settings_min_supported_version");
    candidate.min_supported_version =
        static_cast<int>(signed_parsed);
    if (!detail::parse_u64_152(max_bytes, &parsed))
      return detail::malformed152("settings_max_slot_bytes");
    candidate.max_slot_bytes = parsed;
    if (!detail::parse_i64_152(now, &candidate.now_unix))
      return detail::malformed152("settings_now_unix");
  }
  std::size_t count = 0;
  {
    const std::string line = next();
    const std::string prefix = "slots count=";
    if (line.compare(0, prefix.size(), prefix) != 0)
      return detail::malformed152("slots_count_line");
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_152(line.substr(prefix.size()),
                               &parsed))
      return detail::malformed152("slots_count_number");
    if (parsed > kMaxSlots152)
      return detail::malformed152("slots_count_range");
    count = static_cast<std::size_t>(parsed);
  }
  for (std::size_t i = 0; i < count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields152(next());
    if (fields.size() != 15 || fields[0] != "slot")
      return detail::malformed152("slot_shape");
    Slot152 slot;
    std::string value;
    if (!detail::field_value152(fields, 1, "id", &slot.id))
      return detail::malformed152("slot_id_field");
    if (!detail::field_value152(fields, 2, "name", &value) ||
        !detail::decode_text152(value, &slot.name))
      return detail::malformed152("slot_name_escape");
    if (!detail::field_value152(fields, 3, "kind", &value) ||
        !detail::kind_from152(value, &slot.kind))
      return detail::malformed152("slot_kind");
    if (!detail::field_value152(fields, 4, "occupied",
                                &value) ||
        !detail::parse_flag152(value, &slot.occupied))
      return detail::malformed152("slot_occupied");
    if (!detail::field_value152(fields, 5, "quarantined",
                                &value) ||
        !detail::parse_flag152(value, &slot.quarantined))
      return detail::malformed152("slot_quarantined");
    if (!detail::field_value152(fields, 6, "timestamp_unix",
                                &value) ||
        !detail::parse_i64_152(value, &slot.timestamp_unix))
      return detail::malformed152("slot_timestamp_unix");
    std::int64_t signed_parsed = 0;
    if (!detail::field_value152(fields, 7, "version",
                                &value) ||
        !detail::parse_i64_152(value, &signed_parsed) ||
        signed_parsed < -100000 || signed_parsed > 100000)
      return detail::malformed152("slot_version");
    slot.version = static_cast<int>(signed_parsed);
    if (!detail::field_value152(
            fields, 8, "declared_size_bytes", &value) ||
        !detail::parse_u64_152(value,
                               &slot.declared_size_bytes))
      return detail::malformed152("slot_declared_size_bytes");
    if (!detail::field_value152(fields, 9, "checksum",
                                &value) ||
        !detail::parse_checksum152(value, &slot.checksum))
      return detail::malformed152("slot_checksum");
    if (!detail::field_value152(fields, 10, "thumbnail",
                                &value) ||
        !detail::decode_text152(value, &slot.thumbnail))
      return detail::malformed152("slot_thumbnail_escape");
    if (!detail::field_value152(fields, 11,
                                "playtime_seconds", &value) ||
        !detail::parse_i64_152(value,
                               &slot.playtime_seconds))
      return detail::malformed152("slot_playtime_seconds");
    if (!detail::field_value152(fields, 12, "chapter",
                                &value) ||
        !detail::decode_text152(value, &slot.chapter))
      return detail::malformed152("slot_chapter_escape");
    if (!detail::field_value152(fields, 13, "completion_bp",
                                &value) ||
        !detail::parse_i64_152(value, &signed_parsed) ||
        signed_parsed < -1000000 || signed_parsed > 1000000)
      return detail::malformed152("slot_completion_bp");
    slot.completion_bp = static_cast<int>(signed_parsed);
    if (!detail::field_value152(fields, 14, "payload",
                                &value) ||
        !detail::decode_text152(value, &slot.payload))
      return detail::malformed152("slot_payload_escape");
    candidate.slots.push_back(slot);
  }
  if (next() != "end")
    return detail::malformed152("missing_end");
  if (at != lines.size())
    return detail::malformed152("trailing");
  const std::string error = validate_state152(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity152(
    const Diagnostic152& diagnostic) {
  return std::string(
             diagnostic_kind_name152(diagnostic.kind)) +
         "|" + diagnostic.subject + "|" +
         diagnostic.reference + "|" +
         std::to_string(diagnostic.index);
}
inline std::string commit152(State152* state,
                             State152 candidate) {
  const std::string error = validate_state152(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic152& diagnostic :
       diagnostics152(*state))
    ++before[diagnostic_identity152(diagnostic)];
  for (const Diagnostic152& diagnostic :
       diagnostics152(candidate)) {
    const std::string identity =
        diagnostic_identity152(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err152("EditCreatesDiagnostic",
                    diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Slot152* mutable_slot152(State152* state,
                                const std::string& id) {
  for (Slot152& slot : state->slots)
    if (slot.id == id) return &slot;
  return nullptr;
}
}  // namespace detail

inline std::string add_slot152(State152* state,
                               const Slot152& slot) {
  if (state == nullptr)
    return detail::err152("NullTarget", "add_slot");
  State152 candidate = *state;
  candidate.slots.push_back(slot);
  return detail::commit152(state, std::move(candidate));
}

inline std::string remove_slot152(State152* state,
                                  const std::string& id) {
  if (state == nullptr)
    return detail::err152("NullTarget", "remove_slot");
  if (state->find_slot(id) == nullptr)
    return detail::err152("SlotUnknown", "slot=" + id);
  State152 candidate = *state;
  candidate.slots.erase(
      std::remove_if(candidate.slots.begin(),
                     candidate.slots.end(),
                     [&id](const Slot152& slot) {
                       return slot.id == id;
                     }),
      candidate.slots.end());
  return detail::commit152(state, std::move(candidate));
}

// Renaming onto an existing id would duplicate it
// and is refused by name.
inline std::string rename_slot_id152(
    State152* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err152("NullTarget", "rename_slot_id");
  if (state->find_slot(id) == nullptr)
    return detail::err152("SlotUnknown", "slot=" + id);
  State152 candidate = *state;
  for (Slot152& slot : candidate.slots)
    if (slot.id == id) slot.id = new_id;
  return detail::commit152(state, std::move(candidate));
}

inline std::string set_slot_name152(State152* state,
                                    const std::string& id,
                                    const std::string& name) {
  if (state == nullptr)
    return detail::err152("NullTarget", "set_slot_name");
  if (state->find_slot(id) == nullptr)
    return detail::err152("SlotUnknown", "slot=" + id);
  State152 candidate = *state;
  detail::mutable_slot152(&candidate, id)->name = name;
  return detail::commit152(state, std::move(candidate));
}

inline std::string set_slot_kind152(State152* state,
                                    const std::string& id,
                                    SlotKind152 kind) {
  if (state == nullptr)
    return detail::err152("NullTarget", "set_slot_kind");
  if (state->find_slot(id) == nullptr)
    return detail::err152("SlotUnknown", "slot=" + id);
  State152 candidate = *state;
  detail::mutable_slot152(&candidate, id)->kind = kind;
  return detail::commit152(state, std::move(candidate));
}

inline std::string set_thumbnail152(
    State152* state, const std::string& id,
    const std::string& thumbnail) {
  if (state == nullptr)
    return detail::err152("NullTarget", "set_thumbnail");
  if (state->find_slot(id) == nullptr)
    return detail::err152("SlotUnknown", "slot=" + id);
  State152 candidate = *state;
  detail::mutable_slot152(&candidate, id)->thumbnail =
      thumbnail;
  return detail::commit152(state, std::move(candidate));
}

inline std::string set_chapter152(State152* state,
                                  const std::string& id,
                                  const std::string& chapter) {
  if (state == nullptr)
    return detail::err152("NullTarget", "set_chapter");
  if (state->find_slot(id) == nullptr)
    return detail::err152("SlotUnknown", "slot=" + id);
  State152 candidate = *state;
  detail::mutable_slot152(&candidate, id)->chapter = chapter;
  return detail::commit152(state, std::move(candidate));
}

inline std::string set_playtime152(
    State152* state, const std::string& id,
    std::int64_t playtime_seconds) {
  if (state == nullptr)
    return detail::err152("NullTarget", "set_playtime");
  if (state->find_slot(id) == nullptr)
    return detail::err152("SlotUnknown", "slot=" + id);
  State152 candidate = *state;
  detail::mutable_slot152(&candidate, id)
      ->playtime_seconds = playtime_seconds;
  return detail::commit152(state, std::move(candidate));
}

inline std::string set_completion152(State152* state,
                                     const std::string& id,
                                     int completion_bp) {
  if (state == nullptr)
    return detail::err152("NullTarget", "set_completion");
  if (state->find_slot(id) == nullptr)
    return detail::err152("SlotUnknown", "slot=" + id);
  State152 candidate = *state;
  detail::mutable_slot152(&candidate, id)->completion_bp =
      completion_bp;
  return detail::commit152(state, std::move(candidate));
}

inline std::string set_timestamp152(
    State152* state, const std::string& id,
    std::int64_t timestamp_unix) {
  if (state == nullptr)
    return detail::err152("NullTarget", "set_timestamp");
  if (state->find_slot(id) == nullptr)
    return detail::err152("SlotUnknown", "slot=" + id);
  State152 candidate = *state;
  detail::mutable_slot152(&candidate, id)->timestamp_unix =
      timestamp_unix;
  return detail::commit152(state, std::move(candidate));
}

// Stamp a slot with the injected clock. No system
// clock is read.
inline std::string touch_slot152(State152* state,
                                 const std::string& id) {
  if (state == nullptr)
    return detail::err152("NullTarget", "touch_slot");
  return set_timestamp152(state, id, state->now_unix);
}

// Overwrite the payload in one transaction: declared
// size and checksum are recomputed from the new
// payload and the timestamp takes the injected
// clock, so an overwrite never leaves a stale
// checksum or size behind. Metadata is kept, so
// overwriting an empty slot (no metadata) is
// refused by the missing-metadata diagnostics it
// would create.
inline std::string overwrite_payload152(
    State152* state, const std::string& id,
    const std::string& payload) {
  if (state == nullptr)
    return detail::err152("NullTarget",
                          "overwrite_payload");
  if (state->find_slot(id) == nullptr)
    return detail::err152("SlotUnknown", "slot=" + id);
  State152 candidate = *state;
  Slot152* slot = detail::mutable_slot152(&candidate, id);
  slot->occupied = true;
  slot->payload = payload;
  slot->declared_size_bytes = payload.size();
  slot->checksum = compute_checksum152(payload);
  slot->timestamp_unix = candidate.now_unix;
  if (slot->version == 0)
    slot->version = candidate.current_version;
  return detail::commit152(state, std::move(candidate));
}

// Quarantine contains a slot without touching its
// bytes or metadata; releasing it re-exposes any
// diagnostic it still carries and is refused by
// that diagnostic's name.
inline std::string set_quarantined152(State152* state,
                                      const std::string& id,
                                      bool quarantined) {
  if (state == nullptr)
    return detail::err152("NullTarget", "set_quarantined");
  if (state->find_slot(id) == nullptr)
    return detail::err152("SlotUnknown", "slot=" + id);
  State152 candidate = *state;
  detail::mutable_slot152(&candidate, id)->quarantined =
      quarantined;
  return detail::commit152(state, std::move(candidate));
}

inline std::string set_capacity152(State152* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err152("NullTarget", "set_capacity");
  State152 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit152(state, std::move(candidate));
}

inline std::string set_versions152(
    State152* state, int current_version,
    int min_supported_version) {
  if (state == nullptr)
    return detail::err152("NullTarget", "set_versions");
  State152 candidate = *state;
  candidate.current_version = current_version;
  candidate.min_supported_version = min_supported_version;
  return detail::commit152(state, std::move(candidate));
}

inline std::string set_max_slot_bytes152(
    State152* state, std::uint64_t max_slot_bytes) {
  if (state == nullptr)
    return detail::err152("NullTarget",
                          "set_max_slot_bytes");
  State152 candidate = *state;
  candidate.max_slot_bytes = max_slot_bytes;
  return detail::commit152(state, std::move(candidate));
}

// Advance (or move) the injected clock. Moving it
// so far back that a slot timestamp lands in the
// future is refused by that diagnostic's name.
inline std::string set_now152(State152* state,
                              std::int64_t now_unix) {
  if (state == nullptr)
    return detail::err152("NullTarget", "set_now");
  State152 candidate = *state;
  candidate.now_unix = now_unix;
  return detail::commit152(state, std::move(candidate));
}

inline std::string load_demo152(State152* state) {
  if (state == nullptr)
    return detail::err152("NullTarget", "load_demo");
  State152 candidate = make_demo_state152();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear152(State152* state) {
  if (state == nullptr)
    return detail::err152("NullTarget", "clear");
  State152 candidate;
  candidate.capacity = state->capacity;
  candidate.current_version = state->current_version;
  candidate.min_supported_version =
      state->min_supported_version;
  candidate.max_slot_bytes = state->max_slot_bytes;
  candidate.now_unix = state->now_unix;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

// Heal the first diagnostic, one at a time. The
// heal must strictly reduce the diagnostic count or
// it is refused byte-identical. Repairs that would
// have to invent bytes or compatibility quarantine
// the slot instead; placeholder metadata is
// authored and disclosed through the healed line.
inline std::string heal_first152(State152* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err152("NullTarget", "heal_first");
  const std::vector<Diagnostic152> diagnostics =
      diagnostics152(*state);
  if (diagnostics.empty())
    return detail::err152("NoDiagnostic", "heal_first");
  const Diagnostic152 first = diagnostics.front();
  State152 candidate = *state;
  std::string action;
  const auto slot_at = [&candidate,
                        &first]() -> Slot152* {
    if (first.index >= candidate.slots.size())
      return nullptr;
    return &candidate.slots[first.index];
  };
  switch (first.kind) {
    case DiagnosticKind152::DuplicateSlotId: {
      bool kept = false;
      std::vector<Slot152> kept_slots;
      for (const Slot152& slot : candidate.slots) {
        if (slot.id == first.subject) {
          if (kept) continue;
          kept = true;
        }
        kept_slots.push_back(slot);
      }
      candidate.slots = std::move(kept_slots);
      action = "dropped duplicate row";
      break;
    }
    case DiagnosticKind152::ChecksumMismatch:
    case DiagnosticKind152::TruncatedPayload:
    case DiagnosticKind152::VersionTooNew:
    case DiagnosticKind152::SlotOverSizeCap: {
      Slot152* slot = slot_at();
      if (slot == nullptr)
        return detail::err152("HealTargetMissing",
                              first.detail);
      slot->quarantined = true;
      action =
          "quarantined (bytes and metadata untouched, "
          "load withheld; nothing invented)";
      break;
    }
    case DiagnosticKind152::SizeMismatch: {
      Slot152* slot = slot_at();
      if (slot == nullptr)
        return detail::err152("HealTargetMissing",
                              first.detail);
      slot->declared_size_bytes = slot->payload.size();
      action = "declared size corrected to actual";
      break;
    }
    case DiagnosticKind152::VersionTooOld: {
      Slot152* slot = slot_at();
      if (slot == nullptr)
        return detail::err152("HealTargetMissing",
                              first.detail);
      slot->version = candidate.min_supported_version;
      action =
          "version stamp migrated to minimum supported "
          "(payload untouched, disclosed placeholder "
          "migration)";
      break;
    }
    case DiagnosticKind152::EmptySlotName: {
      Slot152* slot = slot_at();
      if (slot == nullptr)
        return detail::err152("HealTargetMissing",
                              first.detail);
      slot->name = slot->id;
      action = "authored placeholder name from slot id";
      break;
    }
    case DiagnosticKind152::MissingThumbnail: {
      Slot152* slot = slot_at();
      if (slot == nullptr)
        return detail::err152("HealTargetMissing",
                              first.detail);
      slot->thumbnail = "thumb_" + slot->id;
      action =
          "authored disclosed thumbnail placeholder "
          "name (no asset loaded)";
      break;
    }
    case DiagnosticKind152::MissingChapter: {
      Slot152* slot = slot_at();
      if (slot == nullptr)
        return detail::err152("HealTargetMissing",
                              first.detail);
      slot->chapter = "chapter_unknown";
      action = "authored disclosed chapter placeholder";
      break;
    }
    case DiagnosticKind152::MissingTimestamp: {
      Slot152* slot = slot_at();
      if (slot == nullptr)
        return detail::err152("HealTargetMissing",
                              first.detail);
      slot->timestamp_unix = candidate.now_unix;
      action =
          "timestamp stamped from the injected clock "
          "(disclosed, not the original save time)";
      break;
    }
    case DiagnosticKind152::TimestampInFuture: {
      Slot152* slot = slot_at();
      if (slot == nullptr)
        return detail::err152("HealTargetMissing",
                              first.detail);
      slot->timestamp_unix = candidate.now_unix;
      action = "future timestamp clamped to injected clock";
      break;
    }
    case DiagnosticKind152::InvalidPlaytime: {
      Slot152* slot = slot_at();
      if (slot == nullptr)
        return detail::err152("HealTargetMissing",
                              first.detail);
      slot->playtime_seconds =
          std::clamp<std::int64_t>(slot->playtime_seconds, 0,
                                   kMaxPlaytimeSeconds152);
      action =
          "playtime clamped into the plausible range "
          "(unknown becomes disclosed zero)";
      break;
    }
    case DiagnosticKind152::InvalidCompletion: {
      Slot152* slot = slot_at();
      if (slot == nullptr)
        return detail::err152("HealTargetMissing",
                              first.detail);
      slot->completion_bp =
          std::clamp(slot->completion_bp, 0, 10000);
      action = "completion clamped to 0..10000bp";
      break;
    }
    case DiagnosticKind152::EmptySlotWithMetadata: {
      Slot152* slot = slot_at();
      if (slot == nullptr)
        return detail::err152("HealTargetMissing",
                              first.detail);
      const std::string id = slot->id;
      const SlotKind152 kind = slot->kind;
      *slot = make_empty_slot152(id);
      slot->kind = kind;
      action = "stale metadata cleared to canonical empty";
      break;
    }
    case DiagnosticKind152::OccupiedSlotEmptyPayload: {
      Slot152* slot = slot_at();
      if (slot == nullptr)
        return detail::err152("HealTargetMissing",
                              first.detail);
      const std::string id = slot->id;
      const SlotKind152 kind = slot->kind;
      *slot = make_empty_slot152(id);
      slot->kind = kind;
      action =
          "payload-less occupied slot cleared to empty "
          "(no payload invented)";
      break;
    }
    case DiagnosticKind152::CapacityExceeded: {
      candidate.capacity = candidate.slots.size();
      action = "capacity raised to the authored row count";
      break;
    }
  }
  const std::string error = validate_state152(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count152(candidate) >= diagnostics.size())
    return detail::err152("HealDoesNotReduce",
                          first.detail);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name152(
                  first.kind)) +
              " slot=" + first.subject + ": " + action;
  return "";
}

// ---- Honest-gap claims -----------------------------
inline std::string claim_file_io152() {
  return detail::err152(
      "FileIoNotDone",
      "payloads=authored_in_memory:no_save_file_read_or_"
      "written");
}
inline std::string claim_cloud_save152() {
  return detail::err152(
      "CloudSaveNotDone",
      "no_platform_or_network_service_contacted");
}
inline std::string claim_persistence152() {
  return detail::err152(
      "PersistenceNotDone",
      "serialize152=canonical_in_memory_text:not_a_saved_"
      "format");
}
inline std::string claim_real_window152() {
  return detail::err152(
      "RealWindowNotVerified",
      "headless_imgui_only:real_click=NOT_VERIFIED:gpu="
      "NOT_VERIFIED");
}

inline std::string describe152(const State152& state) {
  const Summary152 summary = summary152(state);
  std::string out = "saveslot152";
  out += " slots=" + std::to_string(summary.slot_count);
  out += " occupied=" +
         std::to_string(summary.occupied_count);
  out += " empty=" + std::to_string(summary.empty_count);
  out += " quarantined=" +
         std::to_string(summary.quarantined_count);
  out += " loadable=" +
         std::to_string(summary.loadable_count);
  out += " withheld=" +
         std::to_string(summary.withheld_count);
  out += " diagnostics=" +
         std::to_string(summary.diagnostic_count);
  out += " summary=" + summary.status;
  out += " capacity=" + std::to_string(state.capacity);
  out += " current_version=" +
         std::to_string(state.current_version);
  out += " min_supported_version=" +
         std::to_string(state.min_supported_version);
  out += " now_unix=" + std::to_string(state.now_unix);
  out += " authored_only=";
  out += state.authored_only ? "true" : "false";
  out += " registry=68 i18n=114 cjk_merge=359";
  out += " file_io=NOT_DONE";
  out += " cloud_save=NOT_DONE";
  out += " persistence=NOT_DONE";
  out += " real_window=NOT_VERIFIED";
  out += " real_click=NOT_VERIFIED";
  out += " gpu=NOT_VERIFIED";
  return out;
}

// ---- Section render --------------------------------
struct Probe152 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t slot_count = 0;
  std::size_t occupied_count = 0;
  std::size_t loadable_count = 0;
  std::size_t quarantined_count = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  Summary152 summary;
  std::vector<SlotRow152> slot_rows;
  std::vector<Diagnostic152> diagnostics;
};

struct SectionResult152 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t slot_rows_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t integrity_bars_shown = 0;
};

namespace detail {
inline void apply_edit152(State152* state,
                          const std::string& error,
                          const std::string& status) {
  state->last_error = error;
  if (error.empty()) state->last_status = status;
}
inline void status_text152(const std::string& status) {
  if (status == "ok" || status == "loadable") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "%s", status.c_str());
  } else if (status == "empty" ||
             status == "quarantined") {
    ImGui::TextDisabled("%s", status.c_str());
  } else {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", status.c_str());
    ImGui::PopStyleColor();
  }
}
inline std::string unique_id152(const State152& state,
                                const std::string& stem) {
  for (int n = 1;; ++n) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s_%02d", stem.c_str(),
                  n);
    if (state.find_slot(buf) == nullptr) return buf;
  }
}
}  // namespace detail

inline SectionResult152 render_section152(
    State152* state, Probe152* probe = nullptr) {
  SectionResult152 result;
  Probe152 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe152();
  if (state == nullptr) {
    result.error =
        detail::err152("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Save slot metadata / corruption (152)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Save slot metadata / corruption (152)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Save slots; authored_only, "
      "injected clock, file IO NOT_DONE, cloud save "
      "NOT_DONE, real window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##152"))
    detail::apply_edit152(
        state, load_demo152(state),
        "loaded authored demo (9 rows, 8 distinct, 6 "
        "named diagnostics; payloads are in-memory "
        "text, nothing is read from disk)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##152"))
    detail::apply_edit152(state, clear152(state),
                          "cleared to no slots");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##152")) {
    std::string healed;
    const std::string error = heal_first152(state, &healed);
    detail::apply_edit152(
        state, error,
        "healed " + healed +
            " (corruption quarantines, placeholders "
            "are disclosed)");
  }
  if (ImGui::SmallButton("Add Slot##152")) {
    const std::string id =
        detail::unique_id152(*state, "slot");
    const Slot152 slot = make_slot152(
        id, id, "authored-payload-" + id, state->now_unix,
        state->current_version, "chapter_01", 0, 0);
    detail::apply_edit152(state, add_slot152(state, slot),
                          "added slot " + id);
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Empty Slot##152")) {
    const std::string id =
        detail::unique_id152(*state, "slot");
    detail::apply_edit152(
        state, add_slot152(state, make_empty_slot152(id)),
        "added empty slot " + id);
  }

  const std::vector<SlotRow152> slot_rows =
      slot_rows152(*state);
  const std::vector<Diagnostic152> diagnostics =
      diagnostics152(*state);
  const Summary152 summary = summary152(*state);
  probe->slot_rows = slot_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->slot_count = summary.slot_count;
  probe->occupied_count = summary.occupied_count;
  probe->loadable_count = summary.loadable_count;
  probe->quarantined_count = summary.quarantined_count;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu slots (%zu occupied, %zu empty, %zu "
      "quarantined, %zu loadable, %zu withheld), "
      "capacity %zu, version current %d / minimum %d, "
      "injected now %lld, %zu diagnostics (%zu "
      "checksum, %zu size, %zu version, %zu metadata), "
      "summary %s",
      summary.slot_count, summary.occupied_count,
      summary.empty_count, summary.quarantined_count,
      summary.loadable_count, summary.withheld_count,
      state->capacity, state->current_version,
      state->min_supported_version,
      static_cast<long long>(state->now_unix),
      summary.diagnostic_count, summary.checksum_count,
      summary.size_count, summary.version_count,
      summary.metadata_count, summary.status.c_str());
  ImGui::PopStyleColor();

  // Integrity bars: one per slot row; the fill is
  // the authored completion for loadable slots.
  // Withheld slots (corrupted, quarantined, empty)
  // are grey and named, never shown as a completion
  // percent.
  if (!slot_rows.empty()) {
    const float label_w = 300.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(slot_rows.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##saveslot152_integrity",
            ImVec2(0.0f, canvas_h), true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float bar_x = origin.x + label_w;
      const float bar_w = std::max(
          80.0f, ImGui::GetContentRegionAvail().x - label_w -
                     330.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "slot (integrity)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "completion (loadable only)");
      for (std::size_t i = 0; i < slot_rows.size(); ++i) {
        const SlotRow152& row = slot_rows[i];
        const float y =
            origin.y + 26.0f +
            strip_h * static_cast<float>(i);
        char label[256];
        if (row.verdict.loadable)
          std::snprintf(label, sizeof(label),
                        "%s %s %.2f%% %s", row.id.c_str(),
                        row.chapter.c_str(),
                        static_cast<double>(
                            row.completion_bp) /
                            100.0,
                        row.playtime_text.c_str());
        else
          std::snprintf(label, sizeof(label),
                        "%s withheld", row.id.c_str());
        draw->AddText(
            ImVec2(origin.x + 4.0f, y + 7.0f),
            IM_COL32(215, 218, 226, 255), label);
        const ImVec2 bar_min(bar_x, y + 4.0f);
        const ImVec2 bar_max(bar_x + bar_w,
                             y + strip_h - 6.0f);
        draw->AddRectFilled(bar_min, bar_max,
                            IM_COL32(42, 45, 56, 255));
        if (row.verdict.loadable) {
          const float fraction =
              static_cast<float>(row.completion_bp) /
              10000.0f;
          const ImU32 colour =
              fraction >= 0.5f
                  ? IM_COL32(90, 200, 110, 255)
                  : IM_COL32(240, 200, 90, 255);
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * fraction, bar_max.y),
              colour);
        }
        draw->AddRect(bar_min, bar_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0,
                      1.0f);
        std::string note_text;
        if (row.verdict.loadable) {
          note_text = "loadable v" +
                      std::to_string(row.version) + " " +
                      std::to_string(
                          row.actual_size_bytes) +
                      "B checksum ok";
        } else {
          const std::size_t reason_at =
              row.verdict.status.find("reason=");
          note_text =
              "withheld: " +
              (reason_at == std::string::npos
                   ? row.status
                   : row.verdict.status.substr(
                         reason_at + 7));
        }
        char note[320];
        std::snprintf(note, sizeof(note), "%s",
                      note_text.c_str());
        draw->AddText(ImVec2(bar_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.integrity_bars_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Integrity bars: completion only for loadable "
        "slots; corrupted, quarantined and empty slots "
        "are grey and withheld by name.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic152& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
    }
  }

  if (slot_rows.empty()) {
    ImGui::TextDisabled(
        "No save slots yet; load the authored demo "
        "above (none is invented)");
  } else if (ImGui::BeginTable(
                 "##saveslot152_slots", 8,
                 ImGuiTableFlags_Borders |
                     ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn(
        "Slot", ImGuiTableColumnFlags_WidthFixed, 150.0f);
    ImGui::TableSetupColumn(
        "Name", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Version", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Size", ImGuiTableColumnFlags_WidthFixed, 150.0f);
    ImGui::TableSetupColumn(
        "Playtime", ImGuiTableColumnFlags_WidthFixed,
        110.0f);
    ImGui::TableSetupColumn(
        "Chapter", ImGuiTableColumnFlags_WidthFixed, 130.0f);
    ImGui::TableSetupColumn(
        "Thumbnail", ImGuiTableColumnFlags_WidthFixed,
        170.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const SlotRow152& row : slot_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::Text("%s (%s)", row.id.c_str(),
                  row.kind.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(
          row.name.empty() ? "(empty)" : row.name.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("v%d", row.version);
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%zu/%lluB %s", row.actual_size_bytes,
                  static_cast<unsigned long long>(
                      row.declared_size_bytes),
                  row.checksum_ok ? "cksum ok" : "cksum -");
      ImGui::TableSetColumnIndex(4);
      ImGui::TextUnformatted(row.playtime_text.c_str());
      ImGui::TableSetColumnIndex(5);
      ImGui::TextUnformatted(
          row.chapter.empty() ? "(missing)"
                              : row.chapter.c_str());
      ImGui::TableSetColumnIndex(6);
      ImGui::TextUnformatted(
          row.thumbnail.empty() ? "(missing)"
                                : row.thumbnail.c_str());
      ImGui::TableSetColumnIndex(7);
      detail::status_text152(row.status);
      ++result.slot_rows_shown;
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
  probe->footer = describe152(*state);
  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::saveslot152
