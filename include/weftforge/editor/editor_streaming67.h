#pragma once

// Shuttleforge editor step 17 (sixty-seventh cut,
// 2026-12-26): streaming / world-partition panel,
// data layer. Chunks sit on one uniform grid (cell
// coordinates unique, one authored chunk size),
// carry a resident-memory cost, a load priority and
// a pinned flag for chunks that must stay resident.
// The load radius plus a positive hysteresis band
// gives the unload radius, so a chunk near the
// boundary does not thrash in and out. HLOD levels
// are authored in strictly monotonic level order
// (0, 1, 2, ... with no gaps), their distance
// bands start at zero and never overlap, the detail
// ratio strictly decreases as the level rises and
// the merge group never shrinks. Resident budgets
// cap pinned chunks directly and cap any resident
// estimate by name, never by silent truncation.
// Every field is range-checked and cross-field
// contradictions are refused by name (a hysteresis
// band wider than the load radius, a load radius
// below one chunk, two chunks on one grid cell,
// overlapping HLOD distance bands, a detail ratio
// that rises with level, pinned bytes over the
// resident budget). Edits are transactional: a
// refused edit leaves the panel untouched.
// Serialisation is deterministic (fixed field
// order, exact float round-trip) and deserialise
// is strict and transactional.
//
// Caliber, in plain fields: streamed=false
// everywhere. Nothing here loads, unloads or
// merges a chunk, touches disk or writes files;
// stream is refused by name. Header-only;
// real-window panel rendering and real streaming
// NOT_VERIFIED.

#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace wf::editor::streaming67 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealStreamingVerified = false;
inline constexpr std::size_t kMaxChunks = 4096;
inline constexpr std::size_t kMaxHlodLevels = 16;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr int kMaxGridCoord = 512;
inline constexpr float kMaxChunkSizeM = 1024.0f;
inline constexpr float kMaxRadiusM = 10000.0f;
inline constexpr std::size_t kMaxResidentChunksCap = 4096;
inline constexpr std::uint64_t kMaxResidentBytesCap =
    8589934592ull;  // 8 GiB
inline constexpr std::uint64_t kMaxChunkBytes =
    1073741824ull;  // 1 GiB
inline constexpr int kMaxLoadsPerFrameCap = 256;
inline constexpr int kMaxPriority = 100;
inline constexpr int kMaxMergeGroupChunks = 4096;

enum class ChunkKind { Terrain, City, Interior, Vegetation };

inline const char* chunk_kind_name(ChunkKind kind) {
  switch (kind) {
    case ChunkKind::Terrain: return "terrain";
    case ChunkKind::City: return "city";
    case ChunkKind::Interior: return "interior";
    case ChunkKind::Vegetation: return "vegetation";
  }
  return "unknown";
}

struct StreamingSettings {
  // One uniform grid cell edge, metres.
  float chunk_size_m = 128.0f;
  // Chunks whose centre is within this radius of
  // the viewer are wanted resident.
  float load_radius_m = 512.0f;
  // Extra band beyond the load radius before a
  // resident chunk is wanted unloaded again.
  float hysteresis_m = 64.0f;
  std::size_t max_resident_chunks = 128;
  std::uint64_t max_resident_bytes = 536870912ull;  // 512 MiB
  int max_loads_per_frame = 8;
  bool operator==(const StreamingSettings& o) const {
    return chunk_size_m == o.chunk_size_m &&
           load_radius_m == o.load_radius_m &&
           hysteresis_m == o.hysteresis_m &&
           max_resident_chunks == o.max_resident_chunks &&
           max_resident_bytes == o.max_resident_bytes &&
           max_loads_per_frame == o.max_loads_per_frame;
  }
};

// Unload radius derived from load radius plus the
// hysteresis band; validation keeps it above the
// load radius and inside the radius cap.
inline float unload_radius_m(const StreamingSettings& settings) {
  return settings.load_radius_m + settings.hysteresis_m;
}

struct Chunk {
  std::string id;
  int grid_x = 0;
  int grid_z = 0;
  ChunkKind kind = ChunkKind::Terrain;
  // Resident cost once loaded, bytes.
  std::uint64_t memory_bytes = 1048576ull;
  // Higher loads first when the frame budget is
  // contended; authoring data only here.
  int priority = 50;
  // Pinned chunks count against the resident
  // budget at all times.
  bool pinned = false;
  bool operator==(const Chunk& o) const {
    return id == o.id && grid_x == o.grid_x &&
           grid_z == o.grid_z && kind == o.kind &&
           memory_bytes == o.memory_bytes &&
           priority == o.priority && pinned == o.pinned;
  }
};

struct HlodLevel {
  std::string id;
  // 0 is the finest level; levels are authored in
  // strictly increasing order with no gaps.
  int level = 0;
  // Distance band [min, max) in metres; bands of
  // successive levels must not overlap.
  float min_distance_m = 0.0f;
  float max_distance_m = 256.0f;
  // Fraction of full detail kept, in (0, 1];
  // strictly decreases as the level rises.
  float detail_ratio = 1.0f;
  // Chunks merged into one HLOD proxy; never
  // shrinks as the level rises.
  int merge_group_chunks = 1;
  bool operator==(const HlodLevel& o) const {
    return id == o.id && level == o.level &&
           min_distance_m == o.min_distance_m &&
           max_distance_m == o.max_distance_m &&
           detail_ratio == o.detail_ratio &&
           merge_group_chunks == o.merge_group_chunks;
  }
};

struct StreamingPanel {
  StreamingSettings settings;
  std::vector<Chunk> chunks;
  std::vector<HlodLevel> hlod_levels;
  // Plain caliber: authoring data only, never
  // streamed by this layer.
  bool streamed = false;
  const Chunk* find_chunk(const std::string& id) const {
    for (const Chunk& entry : chunks)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  const Chunk* find_chunk_at(int grid_x, int grid_z) const {
    for (const Chunk& entry : chunks)
      if (entry.grid_x == grid_x && entry.grid_z == grid_z)
        return &entry;
    return nullptr;
  }
  const HlodLevel* find_hlod_level(const std::string& id) const {
    for (const HlodLevel& entry : hlod_levels)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  bool operator==(const StreamingPanel& o) const {
    return settings == o.settings && chunks == o.chunks &&
           hlod_levels == o.hlod_levels &&
           streamed == o.streamed;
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
  const bool bad =
      !std::isfinite(value) ||
      (exclusive_lo ? value <= lo : value < lo) || value > hi;
  if (!bad) return "";
  return std::string("StreamingFieldOutOfRange:") + where + ":" +
         name + "=" + fmt(value) + ":range=" + fmt(lo) + ".." +
         fmt(hi) + (exclusive_lo ? ":exclusive_low=true" : "");
}
}  // namespace detail

inline std::string validate_settings(
    const StreamingSettings& settings) {
  const std::string where = "settings";
  std::string err;
  if (!(err = detail::range_error(where, "chunk_size_m",
                                  settings.chunk_size_m, 0.0f,
                                  kMaxChunkSizeM, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "load_radius_m",
                                  settings.load_radius_m, 0.0f,
                                  kMaxRadiusM, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "hysteresis_m",
                                  settings.hysteresis_m, 0.0f,
                                  kMaxRadiusM, true))
           .empty())
    return err;
  if (settings.load_radius_m < settings.chunk_size_m)
    return "StreamingLoadRadiusBelowChunkSize:settings"
           ":load_radius_m=" +
           detail::fmt(settings.load_radius_m) +
           ":chunk_size_m=" +
           detail::fmt(settings.chunk_size_m);
  if (settings.hysteresis_m > settings.load_radius_m)
    return "StreamingHysteresisOverLoadRadius:settings"
           ":hysteresis_m=" +
           detail::fmt(settings.hysteresis_m) +
           ":load_radius_m=" +
           detail::fmt(settings.load_radius_m);
  if (unload_radius_m(settings) > kMaxRadiusM)
    return "StreamingUnloadRadiusOverCap:settings"
           ":unload_radius_m=" +
           detail::fmt(unload_radius_m(settings)) +
           ":cap_m=" + detail::fmt(kMaxRadiusM);
  if (settings.max_resident_chunks < 1 ||
      settings.max_resident_chunks > kMaxResidentChunksCap)
    return "StreamingFieldOutOfRange:settings"
           ":max_resident_chunks=" +
           std::to_string(settings.max_resident_chunks) +
           ":range=1.." +
           std::to_string(kMaxResidentChunksCap);
  if (settings.max_resident_bytes < 1 ||
      settings.max_resident_bytes > kMaxResidentBytesCap)
    return "StreamingFieldOutOfRange:settings"
           ":max_resident_bytes=" +
           std::to_string(settings.max_resident_bytes) +
           ":range=1.." +
           std::to_string(kMaxResidentBytesCap);
  if (settings.max_loads_per_frame < 1 ||
      settings.max_loads_per_frame > kMaxLoadsPerFrameCap)
    return "StreamingFieldOutOfRange:settings"
           ":max_loads_per_frame=" +
           std::to_string(settings.max_loads_per_frame) +
           ":range=1.." +
           std::to_string(kMaxLoadsPerFrameCap);
  return "";
}

// Single-chunk fields only; grid-cell uniqueness
// and the pinned budget are checked in
// validate_panel.
inline std::string validate_chunk(const Chunk& chunk) {
  if (!detail::valid_id(chunk.id))
    return "StreamingChunkIdInvalid:id=" + chunk.id;
  const std::string where = "id=" + chunk.id;
  if (chunk.grid_x < -kMaxGridCoord ||
      chunk.grid_x > kMaxGridCoord)
    return "StreamingFieldOutOfRange:" + where + ":grid_x=" +
           std::to_string(chunk.grid_x) + ":range=" +
           std::to_string(-kMaxGridCoord) + ".." +
           std::to_string(kMaxGridCoord);
  if (chunk.grid_z < -kMaxGridCoord ||
      chunk.grid_z > kMaxGridCoord)
    return "StreamingFieldOutOfRange:" + where + ":grid_z=" +
           std::to_string(chunk.grid_z) + ":range=" +
           std::to_string(-kMaxGridCoord) + ".." +
           std::to_string(kMaxGridCoord);
  if (chunk.memory_bytes < 1 ||
      chunk.memory_bytes > kMaxChunkBytes)
    return "StreamingFieldOutOfRange:" + where +
           ":memory_bytes=" +
           std::to_string(chunk.memory_bytes) + ":range=1.." +
           std::to_string(kMaxChunkBytes);
  if (chunk.priority < 0 || chunk.priority > kMaxPriority)
    return "StreamingFieldOutOfRange:" + where + ":priority=" +
           std::to_string(chunk.priority) + ":range=0.." +
           std::to_string(kMaxPriority);
  return "";
}

// Single-level fields only; level monotonicity and
// distance-band overlap are checked in
// validate_panel.
inline std::string validate_hlod_level(const HlodLevel& level) {
  if (!detail::valid_id(level.id))
    return "StreamingHlodIdInvalid:id=" + level.id;
  const std::string where = "id=" + level.id;
  if (level.level < 0 ||
      level.level >= static_cast<int>(kMaxHlodLevels))
    return "StreamingFieldOutOfRange:" + where + ":level=" +
           std::to_string(level.level) + ":range=0.." +
           std::to_string(kMaxHlodLevels - 1);
  std::string err;
  if (!(err = detail::range_error(where, "min_distance_m",
                                  level.min_distance_m, 0.0f,
                                  kMaxRadiusM))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "max_distance_m",
                                  level.max_distance_m, 0.0f,
                                  kMaxRadiusM, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "detail_ratio",
                                  level.detail_ratio, 0.0f,
                                  1.0f, true))
           .empty())
    return err;
  if (level.min_distance_m >= level.max_distance_m)
    return "StreamingHlodDistanceBandInverted:" + where +
           ":level=" + std::to_string(level.level) +
           ":min_distance_m=" +
           detail::fmt(level.min_distance_m) +
           ":max_distance_m=" +
           detail::fmt(level.max_distance_m);
  if (level.merge_group_chunks < 1 ||
      level.merge_group_chunks > kMaxMergeGroupChunks)
    return "StreamingFieldOutOfRange:" + where +
           ":merge_group_chunks=" +
           std::to_string(level.merge_group_chunks) +
           ":range=1.." +
           std::to_string(kMaxMergeGroupChunks);
  if (level.level == 0 && level.merge_group_chunks != 1)
    return "StreamingHlodBaseLevelMerges:" + where +
           ":level=0:merge_group_chunks=" +
           std::to_string(level.merge_group_chunks) +
           ":expected=1";
  return "";
}

// Centre of a chunk cell in world metres.
inline void chunk_center_m(const StreamingPanel& panel,
                           const Chunk& chunk, float* x_m,
                           float* z_m) {
  *x_m = (static_cast<float>(chunk.grid_x) + 0.5f) *
         panel.settings.chunk_size_m;
  *z_m = (static_cast<float>(chunk.grid_z) + 0.5f) *
         panel.settings.chunk_size_m;
}

inline float chunk_distance_m(const StreamingPanel& panel,
                              const Chunk& chunk, float viewer_x_m,
                              float viewer_z_m) {
  float x_m = 0.0f, z_m = 0.0f;
  chunk_center_m(panel, chunk, &x_m, &z_m);
  const float dx = x_m - viewer_x_m;
  const float dz = z_m - viewer_z_m;
  return std::sqrt(dx * dx + dz * dz);
}

inline std::size_t pinned_chunk_count(
    const StreamingPanel& panel) {
  std::size_t count = 0;
  for (const Chunk& chunk : panel.chunks)
    if (chunk.pinned) ++count;
  return count;
}

inline std::uint64_t pinned_bytes(const StreamingPanel& panel) {
  std::uint64_t total = 0;
  for (const Chunk& chunk : panel.chunks)
    if (chunk.pinned) total += chunk.memory_bytes;
  return total;
}

inline std::uint64_t total_chunk_bytes(
    const StreamingPanel& panel) {
  std::uint64_t total = 0;
  for (const Chunk& chunk : panel.chunks)
    total += chunk.memory_bytes;
  return total;
}

// Whole-panel validation: settings, every chunk
// and HLOD level, duplicate ids, duplicate grid
// cells, HLOD level monotonicity with no gaps,
// non-overlapping distance bands in level order,
// strictly decreasing detail ratio, non-shrinking
// merge groups and the pinned resident budget.
inline std::string validate_panel(const StreamingPanel& panel) {
  if (panel.streamed)
    return "StreamingStreamedInDataLayer:streamed=true"
           ":expected=false";
  std::string err = validate_settings(panel.settings);
  if (!err.empty()) return err;
  if (panel.chunks.size() > kMaxChunks)
    return "StreamingChunkCountInvalid:count=" +
           std::to_string(panel.chunks.size()) + ":max=" +
           std::to_string(kMaxChunks);
  if (panel.hlod_levels.size() > kMaxHlodLevels)
    return "StreamingHlodCountInvalid:count=" +
           std::to_string(panel.hlod_levels.size()) + ":max=" +
           std::to_string(kMaxHlodLevels);
  for (std::size_t i = 0; i < panel.chunks.size(); ++i) {
    err = validate_chunk(panel.chunks[i]);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.chunks.size(); ++j) {
      if (panel.chunks[j].id == panel.chunks[i].id)
        return "StreamingChunkIdDuplicate:id=" +
               panel.chunks[i].id;
      if (panel.chunks[j].grid_x == panel.chunks[i].grid_x &&
          panel.chunks[j].grid_z == panel.chunks[i].grid_z)
        return "StreamingChunkCellDuplicate:id=" +
               panel.chunks[i].id + ":other_id=" +
               panel.chunks[j].id + ":grid_x=" +
               std::to_string(panel.chunks[i].grid_x) +
               ":grid_z=" +
               std::to_string(panel.chunks[i].grid_z);
    }
  }
  const std::size_t pinned = pinned_chunk_count(panel);
  if (pinned > panel.settings.max_resident_chunks)
    return "StreamingPinnedOverResidentChunkBudget:pinned=" +
           std::to_string(pinned) + ":max_resident_chunks=" +
           std::to_string(panel.settings.max_resident_chunks);
  const std::uint64_t pinned_total = pinned_bytes(panel);
  if (pinned_total > panel.settings.max_resident_bytes)
    return "StreamingPinnedOverResidentByteBudget"
           ":pinned_bytes=" +
           std::to_string(pinned_total) +
           ":max_resident_bytes=" +
           std::to_string(panel.settings.max_resident_bytes);
  for (std::size_t i = 0; i < panel.hlod_levels.size(); ++i) {
    const HlodLevel& level = panel.hlod_levels[i];
    err = validate_hlod_level(level);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.hlod_levels.size();
         ++j)
      if (panel.hlod_levels[j].id == level.id)
        return "StreamingHlodIdDuplicate:id=" + level.id;
    // Levels are authored in order: entry i must be
    // level i, so the sequence is strictly
    // monotonic with no gaps and no repeats.
    if (level.level != static_cast<int>(i))
      return "StreamingHlodLevelNotMonotonic:id=" + level.id +
             ":level=" + std::to_string(level.level) +
             ":expected_level=" + std::to_string(i) +
             ":authored_index=" + std::to_string(i);
    if (i == 0 && level.min_distance_m != 0.0f)
      return "StreamingHlodFirstBandNotAtZero:id=" + level.id +
             ":min_distance_m=" +
             detail::fmt(level.min_distance_m) +
             ":expected=0";
    if (i > 0) {
      const HlodLevel& prev = panel.hlod_levels[i - 1];
      if (level.min_distance_m < prev.max_distance_m)
        return "StreamingHlodDistanceBandOverlap:id=" +
               level.id + ":level=" +
               std::to_string(level.level) +
               ":min_distance_m=" +
               detail::fmt(level.min_distance_m) +
               ":prev_id=" + prev.id + ":prev_max_distance_m=" +
               detail::fmt(prev.max_distance_m);
      if (level.detail_ratio >= prev.detail_ratio)
        return "StreamingHlodDetailRatioNotMonotonic:id=" +
               level.id + ":level=" +
               std::to_string(level.level) + ":detail_ratio=" +
               detail::fmt(level.detail_ratio) + ":prev_id=" +
               prev.id + ":prev_detail_ratio=" +
               detail::fmt(prev.detail_ratio) +
               ":expected=strictly_decreasing";
      if (level.merge_group_chunks < prev.merge_group_chunks)
        return "StreamingHlodMergeGroupShrinks:id=" + level.id +
               ":level=" + std::to_string(level.level) +
               ":merge_group_chunks=" +
               std::to_string(level.merge_group_chunks) +
               ":prev_id=" + prev.id +
               ":prev_merge_group_chunks=" +
               std::to_string(prev.merge_group_chunks);
    }
  }
  return "";
}

// HLOD level whose distance band contains the
// distance, or nullptr in a band gap, beyond the
// last band, or for a negative / non-finite
// distance. Pure lookup; nothing is merged.
inline const HlodLevel* classify_hlod(
    const StreamingPanel& panel, float distance_m) {
  if (!std::isfinite(distance_m) || distance_m < 0.0f)
    return nullptr;
  for (const HlodLevel& level : panel.hlod_levels)
    if (distance_m >= level.min_distance_m &&
        distance_m < level.max_distance_m)
      return &level;
  return nullptr;
}

struct ResidentEstimate {
  std::string error;
  std::size_t resident_chunks = 0;
  std::uint64_t resident_bytes = 0;
  std::size_t pinned_chunks = 0;
  float radius_m = 0.0f;
  // Estimate only: no chunk is loaded or unloaded,
  // and an over-budget estimate is refused by name
  // with the full count, never truncated to fit.
  bool streamed = false;
  bool ok() const { return error.empty(); }
};

// Chunks wanted resident for a viewer position:
// pinned chunks always, plus chunks whose centre
// is within the load radius (or the unload radius
// when keep_hysteresis_band is set, modelling the
// band a resident chunk survives in).
inline ResidentEstimate estimate_resident(
    const StreamingPanel& panel, float viewer_x_m,
    float viewer_z_m, bool keep_hysteresis_band = false) {
  ResidentEstimate estimate;
  estimate.error = validate_panel(panel);
  if (!estimate.error.empty()) return estimate;
  if (!std::isfinite(viewer_x_m) || !std::isfinite(viewer_z_m)) {
    estimate.error =
        "StreamingViewerPositionInvalid:viewer_x_m=" +
        detail::fmt(viewer_x_m) + ":viewer_z_m=" +
        detail::fmt(viewer_z_m);
    return estimate;
  }
  estimate.radius_m = keep_hysteresis_band
                          ? unload_radius_m(panel.settings)
                          : panel.settings.load_radius_m;
  for (const Chunk& chunk : panel.chunks) {
    if (chunk.pinned) ++estimate.pinned_chunks;
    if (chunk.pinned ||
        chunk_distance_m(panel, chunk, viewer_x_m, viewer_z_m) <=
            estimate.radius_m) {
      ++estimate.resident_chunks;
      estimate.resident_bytes += chunk.memory_bytes;
    }
  }
  if (estimate.resident_chunks >
      panel.settings.max_resident_chunks)
    estimate.error =
        "StreamingResidentOverChunkBudget:resident_chunks=" +
        std::to_string(estimate.resident_chunks) +
        ":max_resident_chunks=" +
        std::to_string(panel.settings.max_resident_chunks) +
        ":radius_m=" + detail::fmt(estimate.radius_m) +
        ":truncated=false";
  else if (estimate.resident_bytes >
           panel.settings.max_resident_bytes)
    estimate.error =
        "StreamingResidentOverByteBudget:resident_bytes=" +
        std::to_string(estimate.resident_bytes) +
        ":max_resident_bytes=" +
        std::to_string(panel.settings.max_resident_bytes) +
        ":radius_m=" + detail::fmt(estimate.radius_m) +
        ":truncated=false";
  return estimate;
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string set_settings(StreamingPanel* panel,
                                const StreamingSettings& s) {
  StreamingPanel next = *panel;
  next.settings = s;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_chunk(StreamingPanel* panel,
                             const Chunk& chunk) {
  StreamingPanel next = *panel;
  next.chunks.push_back(chunk);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_chunk(StreamingPanel* panel,
                                const Chunk& chunk) {
  StreamingPanel next = *panel;
  bool found = false;
  for (Chunk& entry : next.chunks)
    if (entry.id == chunk.id) {
      entry = chunk;
      found = true;
    }
  if (!found) return "StreamingChunkUnknown:id=" + chunk.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_chunk(StreamingPanel* panel,
                                const std::string& id) {
  if (panel->find_chunk(id) == nullptr)
    return "StreamingChunkUnknown:id=" + id;
  StreamingPanel next = *panel;
  std::vector<Chunk> kept;
  for (const Chunk& entry : next.chunks)
    if (entry.id != id) kept.push_back(entry);
  next.chunks = kept;
  *panel = next;
  return "";
}
inline std::string add_hlod_level(StreamingPanel* panel,
                                  const HlodLevel& level) {
  StreamingPanel next = *panel;
  next.hlod_levels.push_back(level);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_hlod_level(StreamingPanel* panel,
                                     const HlodLevel& level) {
  StreamingPanel next = *panel;
  bool found = false;
  for (HlodLevel& entry : next.hlod_levels)
    if (entry.id == level.id) {
      entry = level;
      found = true;
    }
  if (!found) return "StreamingHlodUnknown:id=" + level.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_hlod_level(StreamingPanel* panel,
                                     const std::string& id) {
  const HlodLevel* found = panel->find_hlod_level(id);
  if (found == nullptr)
    return "StreamingHlodUnknown:id=" + id;
  // Removing a level would leave a gap in the
  // monotonic sequence; only the last level may go.
  if (found->level !=
      static_cast<int>(panel->hlod_levels.size()) - 1)
    return "StreamingHlodRemoveLeavesGap:id=" + id +
           ":level=" + std::to_string(found->level) +
           ":levels=" +
           std::to_string(panel->hlod_levels.size()) +
           ":expected=remove_last_level_only";
  StreamingPanel next = *panel;
  next.hlod_levels.pop_back();
  *panel = next;
  return "";
}

struct StreamingReport {
  std::string error;
  std::size_t chunk_count = 0;
  std::size_t pinned_count = 0;
  std::uint64_t total_bytes = 0;
  std::uint64_t pinned_total_bytes = 0;
  std::size_t hlod_level_count = 0;
  float load_radius_m = 0.0f;
  float unload_radius_m = 0.0f;
  float hlod_max_distance_m = 0.0f;
  // Report only: nothing is streamed.
  bool streamed = false;
  bool ok() const { return error.empty(); }
};

inline StreamingReport report_streaming(
    const StreamingPanel& panel) {
  StreamingReport report;
  report.error = validate_panel(panel);
  if (!report.error.empty()) return report;
  report.chunk_count = panel.chunks.size();
  report.pinned_count = pinned_chunk_count(panel);
  report.total_bytes = total_chunk_bytes(panel);
  report.pinned_total_bytes = pinned_bytes(panel);
  report.hlod_level_count = panel.hlod_levels.size();
  report.load_radius_m = panel.settings.load_radius_m;
  report.unload_radius_m = unload_radius_m(panel.settings);
  if (!panel.hlod_levels.empty())
    report.hlod_max_distance_m =
        panel.hlod_levels.back().max_distance_m;
  return report;
}

// Streaming chunks is outside the data layer and
// is refused by name.
inline std::string stream(const StreamingPanel& panel) {
  return "StreamingStreamRefused:streamed=" +
         std::string(panel.streamed ? "true" : "false") +
         ":chunks=" + std::to_string(panel.chunks.size()) +
         ":hlod_levels=" +
         std::to_string(panel.hlod_levels.size()) +
         ":load_radius_m=" +
         detail::fmt(panel.settings.load_radius_m) +
         ":real_streaming=NOT_VERIFIED";
}

inline std::string describe_panel(const StreamingPanel& panel) {
  return "StreamingPanel chunks=" +
         std::to_string(panel.chunks.size()) +
         " pinned=" + std::to_string(pinned_chunk_count(panel)) +
         " hlod_levels=" +
         std::to_string(panel.hlod_levels.size()) +
         " load_radius_m=" +
         detail::fmt(panel.settings.load_radius_m) +
         " unload_radius_m=" +
         detail::fmt(unload_radius_m(panel.settings)) +
         " streamed=false"
         " real_window=NOT_VERIFIED"
         " real_streaming=NOT_VERIFIED";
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
inline bool parse_bool(const std::string& text, bool* value) {
  if (text == "0") { *value = false; return true; }
  if (text == "1") { *value = true; return true; }
  return false;
}
inline const char* bool_text(bool value) {
  return value ? "1" : "0";
}
}  // namespace detail

namespace detail {
inline bool chunk_kind_from(const std::string& name,
                            ChunkKind* kind) {
  if (name == "terrain") *kind = ChunkKind::Terrain;
  else if (name == "city") *kind = ChunkKind::City;
  else if (name == "interior") *kind = ChunkKind::Interior;
  else if (name == "vegetation") *kind = ChunkKind::Vegetation;
  else return false;
  return true;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool streamed = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_panel(
    const StreamingPanel& panel) {
  SerializeResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  const StreamingSettings& s = panel.settings;
  std::string& out = result.text;
  out += "streaming67-panel v1\n";
  out += "streamed=false\n";
  out += "settings chunk_size_m=" +
         detail::fmt_f32(s.chunk_size_m) +
         " load_radius_m=" + detail::fmt_f32(s.load_radius_m) +
         " hysteresis_m=" + detail::fmt_f32(s.hysteresis_m) +
         " max_resident_chunks=" +
         std::to_string(s.max_resident_chunks) +
         " max_resident_bytes=" +
         std::to_string(s.max_resident_bytes) +
         " max_loads_per_frame=" +
         std::to_string(s.max_loads_per_frame) + "\n";
  out += "chunks=" + std::to_string(panel.chunks.size()) + "\n";
  for (const Chunk& chunk : panel.chunks)
    out += "chunk id=" + detail::escape(chunk.id) +
           " grid_x=" + std::to_string(chunk.grid_x) +
           " grid_z=" + std::to_string(chunk.grid_z) +
           " kind=" + chunk_kind_name(chunk.kind) +
           " memory_bytes=" +
           std::to_string(chunk.memory_bytes) +
           " priority=" + std::to_string(chunk.priority) +
           " pinned=" + detail::bool_text(chunk.pinned) + "\n";
  out += "hlod_levels=" +
         std::to_string(panel.hlod_levels.size()) + "\n";
  for (const HlodLevel& level : panel.hlod_levels)
    out += "hlod id=" + detail::escape(level.id) +
           " level=" + std::to_string(level.level) +
           " min_distance_m=" +
           detail::fmt_f32(level.min_distance_m) +
           " max_distance_m=" +
           detail::fmt_f32(level.max_distance_m) +
           " detail_ratio=" +
           detail::fmt_f32(level.detail_ratio) +
           " merge_group_chunks=" +
           std::to_string(level.merge_group_chunks) + "\n";
  return result;
}

// Strict, transactional parse: on any refusal the
// target panel is left untouched.
inline std::string deserialize_panel(const std::string& text,
                                     StreamingPanel* panel) {
  const std::vector<std::string> lines =
      detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string("StreamingDeserializeInvalid:line=") +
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
  if (lines.size() < 2 || lines[0] != "streaming67-panel v1")
    return "StreamingDeserializeInvalid:line=1:reason=header";
  if (lines[1] != "streamed=false")
    return "StreamingDeserializeInvalid:line=2:reason="
           "streamed_not_false";
  cursor = 2;
  StreamingPanel next;
  std::vector<std::string> fields;
  std::string value;
  std::uint64_t count = 0;
  std::uint64_t u64 = 0;
  std::int64_t i64 = 0;
  {
    StreamingSettings& s = next.settings;
    if (!next_fields("settings", 6, &fields) ||
        !detail::field_value(fields, 1, "chunk_size_m", &value) ||
        !detail::parse_f32(value, &s.chunk_size_m) ||
        !detail::field_value(fields, 2, "load_radius_m",
                             &value) ||
        !detail::parse_f32(value, &s.load_radius_m) ||
        !detail::field_value(fields, 3, "hysteresis_m",
                             &value) ||
        !detail::parse_f32(value, &s.hysteresis_m) ||
        !detail::field_value(fields, 4, "max_resident_chunks",
                             &value) ||
        !detail::parse_u64(value, &u64) ||
        u64 > kMaxResidentChunksCap ||
        !detail::field_value(fields, 5, "max_resident_bytes",
                             &value) ||
        !detail::parse_u64(value, &s.max_resident_bytes) ||
        !detail::field_value(fields, 6, "max_loads_per_frame",
                             &value) ||
        !detail::parse_i64(value, &i64) ||
        i64 < -2147483648ll || i64 > 2147483647ll)
      return fail("settings_line");
    s.max_resident_chunks = static_cast<std::size_t>(u64);
    s.max_loads_per_frame = static_cast<int>(i64);
  }
  if (!count_line("chunks", kMaxChunks, &count))
    return fail("chunks_count");
  for (std::uint64_t i = 0; i < count; ++i) {
    Chunk chunk;
    std::int64_t grid_x = 0, grid_z = 0, priority = 0;
    if (!next_fields("chunk", 7, &fields) ||
        !detail::field_value(fields, 1, "id", &value) ||
        !detail::unescape(value, &chunk.id) ||
        !detail::field_value(fields, 2, "grid_x", &value) ||
        !detail::parse_i64(value, &grid_x) ||
        grid_x < -2147483648ll || grid_x > 2147483647ll ||
        !detail::field_value(fields, 3, "grid_z", &value) ||
        !detail::parse_i64(value, &grid_z) ||
        grid_z < -2147483648ll || grid_z > 2147483647ll ||
        !detail::field_value(fields, 4, "kind", &value) ||
        !detail::chunk_kind_from(value, &chunk.kind) ||
        !detail::field_value(fields, 5, "memory_bytes",
                             &value) ||
        !detail::parse_u64(value, &chunk.memory_bytes) ||
        !detail::field_value(fields, 6, "priority", &value) ||
        !detail::parse_i64(value, &priority) ||
        priority < -2147483648ll || priority > 2147483647ll ||
        !detail::field_value(fields, 7, "pinned", &value) ||
        !detail::parse_bool(value, &chunk.pinned))
      return fail("chunk_line");
    chunk.grid_x = static_cast<int>(grid_x);
    chunk.grid_z = static_cast<int>(grid_z);
    chunk.priority = static_cast<int>(priority);
    next.chunks.push_back(chunk);
  }
  if (!count_line("hlod_levels", kMaxHlodLevels, &count))
    return fail("hlod_levels_count");
  for (std::uint64_t i = 0; i < count; ++i) {
    HlodLevel level;
    std::int64_t level_no = 0, merge = 0;
    if (!next_fields("hlod", 6, &fields) ||
        !detail::field_value(fields, 1, "id", &value) ||
        !detail::unescape(value, &level.id) ||
        !detail::field_value(fields, 2, "level", &value) ||
        !detail::parse_i64(value, &level_no) ||
        level_no < -2147483648ll || level_no > 2147483647ll ||
        !detail::field_value(fields, 3, "min_distance_m",
                             &value) ||
        !detail::parse_f32(value, &level.min_distance_m) ||
        !detail::field_value(fields, 4, "max_distance_m",
                             &value) ||
        !detail::parse_f32(value, &level.max_distance_m) ||
        !detail::field_value(fields, 5, "detail_ratio",
                             &value) ||
        !detail::parse_f32(value, &level.detail_ratio) ||
        !detail::field_value(fields, 6, "merge_group_chunks",
                             &value) ||
        !detail::parse_i64(value, &merge) ||
        merge < -2147483648ll || merge > 2147483647ll)
      return fail("hlod_line");
    level.level = static_cast<int>(level_no);
    level.merge_group_chunks = static_cast<int>(merge);
    next.hlod_levels.push_back(level);
  }
  if (cursor != lines.size()) return fail("trailing_lines");
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

}  // namespace wf::editor::streaming67
