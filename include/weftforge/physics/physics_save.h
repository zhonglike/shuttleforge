#pragma once

// WEFTFORGE physics: disk persistence integration (WF-M5-008 P2,
// design docs/design/M5_008_PERSISTENCE_DESIGN.md s.3/s.6/s.8/
// s.15/s.16).
//
// Physics state persists inside the ADR-0006 world save directory:
// physics/phys_<cx>_<cz>_<sha8>.wfphys per chunk plus one
// content-named physics header file, referenced from the world
// manifest (schema v2). World and physics data share ONE atomic
// commit header: content files are written and fsynced first,
// then the header is replaced atomically, then unreferenced
// files are collected. A crash exposes either the complete old
// save or the complete new save — never mixed world/physics
// versions.
//
// Save: step-boundary synchronous capture into immutable
// snapshots, a depth-1 write pipeline streaming through a 64 KiB
// buffer with incremental SHA-256, versioned dirty tracking
// (only dirty chunks rewrite; a commit advances saved_version
// only to the snapshot version, so post-snapshot mutations stay
// dirty). Queued teleport commits are not persisted; the report
// counts how many the save point discarded.
//
// Load: into a fresh world only, all-or-nothing by default.
// Chunk states install into the captured-state store and
// materialize through WF-M5-007 restore-on-activation. Partial
// recovery is explicit opt-in (allow_partial_recovery) and
// reports every dropped chunk; a failed default load never
// silently degrades into partial recovery.
//
// Save transactions are mutually exclusive: a whole-save and a
// single-chunk save (or a save during a step) refuse the second
// with Unavailable. Cancel/failure before the commit point
// leaves the previous save intact and every version untouched;
// a retry reuses content-named files already written.

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/physics/physics_save_format.h"
#include "weftforge/physics/physics_world.h"
#include "weftforge/world/partition.h"
#include "weftforge/world/world_save.h"

namespace wf::physics {

struct PhysicsSaveReport {
  std::size_t chunks_written = 0;
  std::size_t chunks_kept = 0;  // clean chunks whose files were reused
  std::size_t bodies_saved = 0;
  std::uint64_t bytes_written = 0;
  std::uint64_t shape_descriptor_bytes = 0;
  std::size_t pending_teleport_commits_at_save = 0;
  std::size_t nonpersistent_bodies_excluded = 0;
  double capture_ms = 0.0;
  double write_ms = 0.0;
};

struct PhysicsChunkDrop {
  world::ChunkCoord coord{};
  Error error;
  std::size_t bodies_dropped = 0;
};

struct ShapeMigrationRecord {
  std::array<std::uint8_t, 32> content_hash{};
  std::uint32_t from_cook_version = 0;
  std::uint32_t to_cook_version = 0;
};

struct PhysicsLoadReport {
  std::size_t chunks_loaded = 0;
  std::size_t bodies_loaded = 0;
  std::size_t shapes_registered = 0;
  std::size_t shapes_cooked = 0;
  int format_version_found = 0;
  int state_version_found = 0;
  bool migrated = false;  // pre-v2 save or older state/cook versions
  std::vector<PhysicsChunkDrop> dropped;  // partial recovery only
  std::vector<ShapeMigrationRecord> shape_migrations;
  std::vector<std::string> tmp_leftovers;
  // Queued teleport commits are never persisted, so a loaded
  // world always starts with an empty queue (0 by construction).
  std::size_t teleport_commits_dropped = 0;
  double parse_ms = 0.0;
  double cook_wait_ms = 0.0;
};

// Test-only fault injection (design s.12 F1/F3 shapes).
struct PhysicsSaveFaultInjection {
  bool fail_next_file_write = false;
  int fail_after_n_files = -1;  // fail the (n+1)-th file write
  bool corrupt_next_written_file = false;
};

// Observable points of the save transaction, exposed for crash
// fault injection (WF-M5-008 P3, design S8). The hook runs
// synchronously on the saving thread at each point; a crash
// injected there must leave either the complete old save or
// the complete new save loadable.
enum class PhysicsSaveCommitPoint {
  ContentFilesWritten,   // chunk + header content files written & fsynced
  ContentFilesSynced,    // content directories fsynced, header commit pending
  TempHeaderPersisted,   // temp header written + fsynced, rename pending
  HeaderReplaced,        // atomic rename done, directory fsync pending
  DirectoryPersisted,    // save directory fsynced; commit durable
  OrphanFileCollected,   // one unreferenced file reclaimed (repeats)
  // WF-M6-005 crash-injection seams (appended; existing
  // values unchanged). Each fires at most once per save, on
  // the writer thread, for the first content file / first
  // kept chunk.
  ContentWritePending,    // plan done, first content write not started
  ContentWriteInProgress, // first 64 KiB slice of first content file written
  ContentFileFlushed,     // first content file synced+closed, rename pending
  KeptChunkValidated,     // a kept chunk passed re-read + SHA-256 validation
};

struct PhysicsSaveOptions {
  std::atomic<bool>* cancel = nullptr;
  std::function<void(PhysicsSaveCommitPoint)> at_commit_point;
  // Test seam: runs on the calling thread after the capture
  // phase, while the writer is still streaming snapshots (the
  // post-snapshot mutation interleave point, design S22).
  std::function<void()> after_capture_phase;
  // Runs on the writer thread after each chunk file lands.
  std::function<void(world::ChunkCoord)> after_chunk_written;
  PhysicsSaveFaultInjection faults;
  PhysicsSaveReport* partial_report = nullptr;  // filled on abort
  DescriptorBudgets budgets{};
};

struct PhysicsLoadFaultInjection {
  bool fail_next_cook_on_load = false;
};

struct PhysicsLoadOptions {
  bool allow_partial_recovery = false;
  double cook_timeout_seconds = 30.0;
  PhysicsLoadFaultInjection faults;
  DescriptorBudgets budgets{};
};

struct CombinedSaveReport {
  world::SaveReport world;
  PhysicsSaveReport physics;
};

struct CombinedLoadResult {
  std::unique_ptr<world::WorldInstance> instance;
  std::unique_ptr<PhysicsWorld> physics;
};

// Combined world+physics save: one transaction, one commit
// header. On success the saved resident chunks' world dirty
// flags are cleared and physics saved_versions advance to the
// snapshot versions. `resident_chunks` mirrors save_world.
Result<CombinedSaveReport> save_world_and_physics(
    world::WorldInstance& instance, PhysicsWorld& physics,
    const std::string& save_dir,
    const std::vector<world::ChunkCoord>& resident_chunks = {},
    const PhysicsSaveOptions& options = {});

// Single-chunk combined save (streaming unload path): persists
// one chunk's world + physics state in the same single-commit
// transaction. Mutually exclusive with any other save.
Result<CombinedSaveReport> save_chunk_and_physics(
    world::WorldInstance& instance, PhysicsWorld& physics,
    const std::string& save_dir, world::ChunkCoord coord,
    const PhysicsSaveOptions& options = {});

// Physics-only save into an existing world save (the world
// header lineage is preserved; NotFound when no world save
// exists — physics never creates a save on its own).
Result<PhysicsSaveReport> save_physics(PhysicsWorld& physics,
                                       const std::string& save_dir,
                                       const PhysicsSaveOptions& options = {});
Result<PhysicsSaveReport> save_chunk_physics(
    PhysicsWorld& physics, const std::string& save_dir, world::ChunkCoord coord,
    const PhysicsSaveOptions& options = {});

// Combined load: world first (all-or-nothing), then physics
// into a fresh PhysicsWorld configured from the save. A physics
// failure in default mode fails the whole load (no physics-less
// world is silently delivered). `physics_config` supplies
// host-side settings (region budget, terrain content provider
// is host-wired afterwards); saved dt/gravity/solver/step index
// override it when the save carries physics state.
Result<CombinedLoadResult> load_world_and_physics(
    const std::string& save_dir, PhysicsWorldConfig physics_config,
    const PhysicsLoadOptions& options = {},
    world::LoadReport* world_report = nullptr,
    PhysicsLoadReport* physics_report = nullptr);

// Loads all saved physics state into a fresh PhysicsWorld
// (no bodies, empty captured store). Chunk states land in the
// captured-state store; restore happens on region activation.
// A save without physics state is a physics-fresh success.
Status load_physics(PhysicsWorld& physics, const std::string& save_dir,
                    std::uint64_t expected_salt,
                    const PhysicsLoadOptions& options = {},
                    PhysicsLoadReport* report = nullptr);

// Loads one chunk's saved physics state into the captured-state
// store (streaming path). NotFound when the chunk has no saved
// physics state. Does not apply the saved simulation
// configuration (that comes from the whole-world load).
Status load_chunk_physics(PhysicsWorld& physics, const std::string& save_dir,
                          world::ChunkCoord coord, std::uint64_t expected_salt,
                          const PhysicsLoadOptions& options = {},
                          PhysicsLoadReport* report = nullptr);

// Stages saved physics for chunks about to activate: for each
// coord without a retained state, load_chunk_physics runs
// (NotFound = generation fallback, success). The host calls
// this before sync_regions so restore-on-activation finds the
// state in the store.
Status stage_saved_physics_for_activation(
    PhysicsWorld& physics, const std::string& save_dir,
    std::uint64_t expected_salt,
    const std::vector<world::ChunkCoord>& coords,
    const PhysicsLoadOptions& options = {},
    PhysicsLoadReport* report = nullptr);

// Wires the partition dirty-unload hooks to the combined save:
// a chunk is dirty when its world state or physics state (live
// or retained-captured) is unsaved; saving runs the
// single-chunk combined transaction. The partition must not
// outlive `instance`/`physics`.
void bind_physics_persistence(world::WorldPartition& partition,
                              world::WorldInstance& instance,
                              PhysicsWorld& physics, std::string save_dir,
                              PhysicsSaveOptions options = {});

}  // namespace wf::physics
