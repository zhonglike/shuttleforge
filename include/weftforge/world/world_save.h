#pragma once

// WEFTFORGE world: world-state persistence (WF-M4-003, ADR-0006;
// schema v2 physics extension WF-M5-008 P2).
//
// A world save is a directory: world.wfsave.json (header + chunk
// manifest), chunks/chunk_<cx>_<cz>_<sha8>.json per chunk, and
// (schema v2) physics/phys_<cx>_<cz>_<sha8>.wfphys per chunk plus
// one content-named physics header file. Saves are incremental
// (only dirty chunks rewrite), crash-safe (content-named files +
// one atomic header replacement as the single commit point for
// world + physics data), and loads are all-or-nothing with named
// errors. Unloaded chunks keep their manifest entries and state
// across saves. Single-chunk save/load supports streaming without
// touching the rest of the save.
//
// Schema v2 is additive over v1: a manifest entry gains optional
// physics_file/physics_sha256 fields and the header gains an
// optional physics object naming the physics header file. A v1
// save loads unchanged (physics fields absent = no saved physics
// state); the next save writes schema v2. An entry may carry a
// physics file without a world chunk file (physics-only chunk:
// its world content was never saved; world load treats it as
// unsaved and falls back to generation).

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/world/world_instance.h"

namespace wf::world {

inline constexpr int kWorldSaveSchemaVersion = 2;
// Chunk object files keep their own format version; v2 did not
// change the chunk payload, so chunk bytes (and hashes) are
// unchanged by the header schema bump.
inline constexpr int kChunkSchemaVersion = 1;

struct SaveReport {
  std::size_t chunks_written = 0;
  std::size_t chunks_kept = 0;
  std::size_t files_collected = 0;  // unreferenced files removed
  std::uint64_t bytes_written = 0;
};

struct LoadReport {
  std::size_t chunks_loaded = 0;
  std::size_t objects_loaded = 0;
  int schema_version_found = 0;
  bool migrated = false;
  // Interrupted-save leftovers found in the save directory. Reported,
  // never adopted.
  std::vector<std::string> tmp_leftovers;
};

struct ChunkManifestEntry {
  ChunkCoord coord;
  std::string file;  // relative to <save>/chunks/ (empty: physics-only entry)
  std::string sha256;
  std::size_t object_count = 0;
  // Schema v2 physics extension (empty: no saved physics state).
  std::string physics_file;  // relative to <save>/physics/
  std::string physics_sha256;
  bool has_world_file() const { return !file.empty(); }
  bool has_physics_file() const { return !physics_file.empty(); }
};

// Parsed world save header (the single atomic commit head). The
// physics fields are empty for pre-v2 saves and for saves that
// never persisted physics state.
struct WorldSaveHeader {
  std::string world_name;
  std::uint64_t seed = 0;
  std::uint64_t salt = 0;
  std::uint64_t next_id_counter = 1;
  int schema_version = 0;
  bool migrated = false;  // an older schema was upgraded in memory
  TimeSnapshot time;
  std::map<ChunkCoord, ChunkManifestEntry> chunks;
  std::string physics_header_file;    // relative to <save>/physics/
  std::string physics_header_sha256;
};

// Saves the instance's persistent state into `save_dir` (created when
// missing). `resident_chunks` lists chunks currently resident in the
// instance; manifest entries for non-resident chunks are preserved
// untouched (including their physics fields). When resident_chunks
// is empty, residency is derived from chunks holding objects plus
// dirty chunks. Only dirty resident chunks are rewritten. On success
// the caller clears the saved chunks' dirty flags (the instance is
// const here).
Result<SaveReport> save_world(const WorldInstance& instance, const std::string& save_dir,
                              const std::vector<ChunkCoord>& resident_chunks = {});

// Loads a whole world save. All-or-nothing: on any error no instance
// is produced and the save on disk is untouched.
Result<std::unique_ptr<WorldInstance>> load_world(const std::string& save_dir,
                                                  LoadReport* report = nullptr);

// Reads only the chunk manifest (no object data). Used by streaming
// to decide whether a chunk has saved state.
Result<std::vector<ChunkManifestEntry>> read_chunk_manifest(const std::string& save_dir);

// Persists one resident chunk (streaming unload path). Updates the
// manifest entry and header lineage (time/counter) atomically. The
// chunk's physics manifest fields are preserved.
Result<SaveReport> save_chunk(const WorldInstance& instance, const std::string& save_dir,
                              ChunkCoord coord);

// Loads one chunk's saved objects into the instance. NotFound when
// the chunk has no saved world state (caller falls back to
// generation); a physics-only entry is NotFound here.
Status load_chunk(WorldInstance& instance, const std::string& save_dir, ChunkCoord coord);

// --- Save-transaction primitives (WF-M5-008 P2) ---------------------
// The combined world+physics save (physics/physics_save.h) builds
// its transaction from these: content files are written and fsynced
// first, then commit_world_save_header performs the single atomic
// commit (temp header write + fsync + rename + directory fsync),
// then unreferenced files are collected.

// Reads and validates the save header (schema 0..2; older schemas
// migrate in memory and set `migrated`). NotFound when no header
// file exists.
Result<WorldSaveHeader> read_world_save_header(const std::string& save_dir);

// True when a header file exists but its bytes are not valid
// JSON (torn write / power-loss corruption). Distinct from a
// parseable header with an unsupported schema or wrong format
// tag, which is a version problem, not corruption: full
// combined saves may restart lineage over corrupt headers
// (WF-M6-017 rollback closure) but must never silently
// overwrite a newer-version save.
bool world_save_header_corrupt(const std::string& save_dir);

// Observable points inside the single header commit, exposed
// for crash fault injection (WF-M5-008 P3, design S8). The hook
// runs synchronously on the committing thread; production code
// leaves it empty.
enum class SaveCommitPoint {
  TempHeaderPersisted,  // temp header written + fsynced, rename pending
  HeaderReplaced,       // atomic rename done, directory fsync pending
  DirectoryPersisted,   // save directory fsynced; commit durable
};

// The single commit point: writes `header` as schema v2 to a
// temporary header file, fsyncs it, atomically renames it over
// world.wfsave.json, and fsyncs the save directory.
Status commit_world_save_header(
    const std::string& save_dir, const WorldSaveHeader& header,
    const std::function<void(SaveCommitPoint)>& at_commit_point = {});

// Writes one resident chunk's world file (content-named, fsynced
// via the atomic write path) without committing the header.
// Returns the manifest entry (physics fields left empty; the
// caller merges them). Counts as chunks_written even when the
// content-named file already existed (identical by construction).
Result<ChunkManifestEntry> write_world_chunk_file(const WorldInstance& instance,
                                                  const std::string& save_dir,
                                                  ChunkCoord coord, SaveReport& report);

// Deletes content-named chunk/physics files under chunks/ and
// physics/ that `header` does not reference. Runs only after the
// header commit; a crash during collection leaves orphans, never
// a dangling reference. `.tmp` leftovers are reported (see
// scan_save_tmp_leftovers), never collected here.
Status collect_unreferenced_save_files(
    const std::string& save_dir, const WorldSaveHeader& header,
    std::size_t& collected,
    const std::function<void(std::size_t)>& after_file_collected = {});

// Interrupted-save leftovers (`*.tmp` and physics `.tmp_*` files)
// in the save directory. Reported, never adopted.
std::vector<std::string> scan_save_tmp_leftovers(const std::string& save_dir);

// SHA-256 hex digest (save integrity). Exposed for tests/tools.
std::string sha256_hex(const std::string& data);
std::string sha256_hex(const std::uint8_t* data, std::size_t size);

}  // namespace wf::world
