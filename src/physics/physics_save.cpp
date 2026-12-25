#include "weftforge/physics/physics_save.h"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <condition_variable>
#include <fstream>
#include <limits>
#include <map>
#include <mutex>
#include <set>
#include <thread>
#include <unordered_set>

#include "weftforge/core/filesystem.h"
#include "weftforge/core/sha256.h"

namespace wf::physics {

namespace {

using world::ChunkCoord;
using Clock = std::chrono::steady_clock;

double elapsed_ms(Clock::time_point since) {
  return std::chrono::duration<double, std::milli>(Clock::now() - since).count();
}

std::string coord_label(ChunkCoord coord) {
  return "(" + std::to_string(coord.cx) + "," + std::to_string(coord.cz) + ")";
}

std::string hash_label(const std::array<std::uint8_t, 32>& hash) {
  Sha256Digest digest;
  std::memcpy(digest.bytes, hash.data(), hash.size());
  return digest.hex().substr(0, 16);
}

bool shape_referenced(const PhysicsBodyRecord& body) {
  return body.shape.valid();
}

// Depth-1 hand-off queue between the capture phase (calling
// thread) and the writer thread (design s.15.1). The producer
// waits for the writer to go idle before capturing the next
// chunk, so at most ONE chunk snapshot is resident at any
// moment (in the slot or in the writer's hands) — the S21
// peak bound (design s.15.4) is derived for a single resident
// snapshot; a second resident snapshot would double the
// 616 B/body record working set and break it.
template <typename T>
class DepthOneQueue {
 public:
  // Blocks until no snapshot is resident (slot empty and the
  // writer is not processing one).
  void wait_idle() {
    std::unique_lock<std::mutex> lock(mutex_);
    idle_.wait(lock, [this] { return !slot_.has_value() && !busy_; });
  }
  void push(T item) {
    std::unique_lock<std::mutex> lock(mutex_);
    full_.wait(lock, [this] { return !slot_.has_value(); });
    slot_ = std::move(item);
    empty_.notify_one();
  }
  // Returns false when the queue is closed and drained. A
  // successful pop marks the writer busy until done() runs.
  bool pop(T& out) {
    std::unique_lock<std::mutex> lock(mutex_);
    empty_.wait(lock, [this] { return slot_.has_value() || closed_; });
    if (!slot_.has_value()) {
      return false;
    }
    out = std::move(slot_.value());
    slot_.reset();
    busy_ = true;
    full_.notify_one();
    return true;
  }
  void done() {
    std::lock_guard<std::mutex> lock(mutex_);
    busy_ = false;
    idle_.notify_all();
  }
  void close() {
    std::lock_guard<std::mutex> lock(mutex_);
    closed_ = true;
    empty_.notify_all();
    idle_.notify_all();
  }

 private:
  std::mutex mutex_;
  std::condition_variable full_;
  std::condition_variable empty_;
  std::condition_variable idle_;
  std::optional<T> slot_;
  bool busy_ = false;
  bool closed_ = false;
};

struct FaultState {
  PhysicsSaveFaultInjection faults;
  int files_written = 0;
  bool corrupt_consumed = false;
  // WF-M6-005 crash-injection seam hook (test-only; null in
  // production saves). Fires the four appended commit points
  // at most once each.
  std::function<void(PhysicsSaveCommitPoint)> seam_hook;
  bool seam_pending_fired = false;
  bool seam_in_progress_fired = false;
  bool seam_flushed_fired = false;
};

struct StreamedWrite {
  std::string file_name;
  std::string sha256_hex;
  std::array<std::uint8_t, 32> digest_bytes{};
  std::uint64_t bytes = 0;
  bool kept_existing = false;
};

// Streams `bytes` through a 64 KiB buffer into a temp file with
// incremental SHA-256, fsyncs, then renames to the content-named
// final file (or reuses the identical existing file). The final
// name is `<name_prefix><sha8>.wfphys`.
Result<StreamedWrite> stream_write_content_named(const std::string& dir,
                                                 const std::string& name_prefix,
                                                 const std::vector<std::uint8_t>& bytes,
                                                 FaultState& fault_state,
                                                 std::uint64_t temp_counter) {
  if (fault_state.faults.fail_next_file_write ||
      (fault_state.faults.fail_after_n_files >= 0 &&
       fault_state.files_written >= fault_state.faults.fail_after_n_files)) {
    return make_error(ErrorCode::IoError,
                      "physics file write failed (injected test fault)");
  }
  if (fault_state.seam_hook && !fault_state.seam_pending_fired) {
    fault_state.seam_pending_fired = true;
    fault_state.seam_hook(PhysicsSaveCommitPoint::ContentWritePending);
  }
  const std::string temp_name = ".tmp_" + std::to_string(temp_counter);
  const std::string temp_path = fs::join_path(dir, temp_name);
  Sha256Hasher hasher;
  {
    auto writer = fs::BinaryFileWriter::create(temp_path);
    if (!writer) {
      return writer.error();
    }
    constexpr std::size_t kBufferBytes = 64 * 1024;
    std::size_t offset = 0;
    while (offset < bytes.size()) {
      const std::size_t slice = std::min(kBufferBytes, bytes.size() - offset);
      hasher.update(bytes.data() + offset, slice);
      if (Status status = writer.value().write(bytes.data() + offset, slice); !status) {
        return status.error();
      }
      offset += slice;
      if (fault_state.seam_hook && !fault_state.seam_in_progress_fired) {
        fault_state.seam_in_progress_fired = true;
        fault_state.seam_hook(PhysicsSaveCommitPoint::ContentWriteInProgress);
      }
    }
    if (Status status = writer.value().sync(); !status) {
      return status.error();
    }
    if (Status status = writer.value().close(); !status) {
      return status.error();
    }
  }
  if (fault_state.seam_hook && !fault_state.seam_flushed_fired) {
    fault_state.seam_flushed_fired = true;
    fault_state.seam_hook(PhysicsSaveCommitPoint::ContentFileFlushed);
  }
  const Sha256Digest digest_value = hasher.finish();
  const std::string digest = digest_value.hex();
  StreamedWrite result;
  result.file_name = name_prefix + digest.substr(0, 8) + ".wfphys";
  result.sha256_hex = digest;
  std::memcpy(result.digest_bytes.data(), digest_value.bytes, 32);
  result.bytes = bytes.size();
  if (fault_state.faults.corrupt_next_written_file && !fault_state.corrupt_consumed) {
    fault_state.corrupt_consumed = true;
    // Flip one byte after hashing: the manifest hash no longer
    // matches the file content (load must reject by name).
    std::fstream file(temp_path, std::ios::binary | std::ios::in | std::ios::out);
    if (file) {
      const std::streamoff at = bytes.size() > 100 ? 100 : 0;
      file.seekg(at);
      char byte = 0;
      file.get(byte);
      file.seekp(at);
      file.put(static_cast<char>(byte ^ 0xFF));
      file.flush();
    }
  }
  const std::string final_path = fs::join_path(dir, result.file_name);
  if (fs::file_exists(final_path)) {
    // Content-addressed reuse must verify the existing
    // file, never trust the name alone (WF-M6-017 power-
    // loss finding): a torn write can leave a truncated
    // or stale-sector file under the correct content name;
    // reusing it would commit a header whose SHA-256 the
    // file does not satisfy. Verify size + SHA-256; on
    // mismatch atomically replace with the fresh temp.
    bool verified = false;
    if (auto existing = fs::read_binary_file(final_path); existing) {
      verified = existing.value().size() == bytes.size() &&
                 sha256(existing.value().data(), existing.value().size()).hex() == digest;
    }
    if (verified) {
      (void)fs::remove_file(temp_path);
      result.kept_existing = true;
    } else if (Status status = fs::rename_file(temp_path, final_path); !status) {
      return status.error();
    }
  } else if (Status status = fs::rename_file(temp_path, final_path); !status) {
    return status.error();
  }
  ++fault_state.files_written;
  return result;
}

struct WrittenChunk {
  ChunkCoord coord{};
  // Digest bytes, not heap strings: retained per-chunk
  // bookkeeping counts against the S21 bound.
  std::array<std::uint8_t, 32> digest_bytes{};
  std::uint64_t bytes = 0;
  bool kept_existing = false;
  std::size_t bodies = 0;
  // Only the referenced shape hashes are retained past the
  // write: keeping every written chunk's full state alive until
  // commit would make save peak memory O(world), violating the
  // S21 bound (design s.15.4). Retained bookkeeping stays in
  // flat vectors (no per-chunk tree nodes) so the retained
  // bytes per chunk stay minimal against the same bound.
  std::vector<std::array<std::uint8_t, 32>> shape_hashes;
};

// Per-chunk referenced descriptor bytes from a hash set (the
// hash-set form of chunk_descriptor_bytes, so written/kept
// chunks need not retain their full states).
Result<std::uint64_t> descriptor_bytes_for_hashes(
    const std::vector<ShapeDescriptorEntry>& table,
    const std::vector<std::array<std::uint8_t, 32>>& hashes,
    const DescriptorBudgets& budgets) {
  std::map<std::array<std::uint8_t, 32>, std::size_t> sizes;
  for (const ShapeDescriptorEntry& entry : table) {
    sizes[entry.content_hash] = entry.canonical_bytes.size();
  }
  std::uint64_t total = 0;
  for (const auto& hash : hashes) {
    auto it = sizes.find(hash);
    if (it == sizes.end()) {
      return make_error(ErrorCode::NotFound,
                        "chunk references shape hash absent from descriptor table");
    }
    if (total > std::numeric_limits<std::uint64_t>::max() - it->second) {
      return make_error(ErrorCode::CapacityExceeded,
                        "chunk descriptor byte accounting overflow");
    }
    total += it->second;
  }
  if (total > budgets.max_chunk_bytes) {
    return make_error(ErrorCode::CapacityExceeded,
                      "descriptor budget exceeded: per-chunk referenced " +
                          std::to_string(total) + " bytes > limit " +
                          std::to_string(budgets.max_chunk_bytes));
  }
  return total;
}

std::vector<std::array<std::uint8_t, 32>> referenced_hashes(
    const PhysicsChunkState& state) {
  std::vector<std::array<std::uint8_t, 32>> out;
  // Exact reserve from the provable bound (at most one hash
  // per body): push_back growth would transiently hold two
  // buffers and its capacity diverges by STL growth factor
  // (libstdc++ 2x vs MSVC 1.5x), which broke the S21
  // Windows peak bound (WF-M6-011).
  out.reserve(state.bodies.size());
  for (const PhysicsBodyRecord& body : state.bodies) {
    if (shape_referenced(body)) {
      out.push_back(body.shape.content_hash);
    }
  }
  std::sort(out.begin(), out.end());
  out.erase(std::unique(out.begin(), out.end()), out.end());
  // The retained vector must not keep the per-body capacity:
  // 500 bodies would otherwise retain 16 KiB per written
  // chunk against the S21 bound.
  out.shrink_to_fit();
  return out;
}

struct SaveTx {
  PhysicsWorld& physics;
  world::WorldInstance* instance;  // null = physics-only save
  std::string save_dir;
  std::vector<ChunkCoord> resident_chunks;
  std::optional<ChunkCoord> single_chunk;
  PhysicsSaveOptions options;
};

Result<CombinedSaveReport> run_save_tx(const SaveTx& tx) {
  PhysicsWorld& physics = tx.physics;
  const PhysicsSaveOptions& options = tx.options;
  CombinedSaveReport report;
  PhysicsSaveReport& physics_report = report.physics;
  const auto tx_started = Clock::now();

  const std::string chunks_dir = fs::join_path(tx.save_dir, "chunks");
  const std::string physics_dir = fs::join_path(tx.save_dir, "physics");
  if (Status status = fs::ensure_directory(tx.save_dir); !status) return status.error();
  if (Status status = fs::ensure_directory(chunks_dir); !status) return status.error();
  if (Status status = fs::ensure_directory(physics_dir); !status) return status.error();

  auto existing = world::read_world_save_header(tx.save_dir);
  const bool have_existing = existing.ok();
  if (!have_existing && existing.error().code != ErrorCode::NotFound) {
    // Rollback closure (WF-M6-017): a full combined save
    // may restart lineage over a torn (invalid-JSON)
    // header left by power loss; it writes a complete new
    // header and GCs unreferenced files. Parseable but
    // unsupported headers (newer schema / wrong format)
    // still refuse, as do physics-only and single-chunk
    // transactions, which preserve lineage.
    const bool recoverable = tx.instance != nullptr && !tx.single_chunk.has_value() &&
                             world::world_save_header_corrupt(tx.save_dir);
    if (!recoverable) {
      return existing.error();
    }
  }
  if (!have_existing && tx.instance == nullptr) {
    return make_error(ErrorCode::NotFound,
                      "physics save requires an existing world save header in " +
                          tx.save_dir);
  }
  world::WorldSaveHeader header = have_existing ? existing.value() : world::WorldSaveHeader{};
  const std::uint64_t salt_check =
      tx.instance != nullptr ? tx.instance->salt() : header.salt;

  auto plan_result = physics.begin_physics_save();
  if (!plan_result) {
    return plan_result.error();
  }
  PhysicsWorld::PhysicsSavePlan plan = plan_result.value();
  if (tx.single_chunk.has_value()) {
    // A single-chunk transaction commits only its own chunk's
    // version; other dirty chunks keep their unsaved versions
    // (committing them without writing their files would lose
    // their mutations).
    const ChunkCoord only = tx.single_chunk.value();
    PhysicsWorld::PhysicsSavePlan restricted;
    restricted.snapshot_step = plan.snapshot_step;
    restricted.pending_teleport_commits = plan.pending_teleport_commits;
    restricted.nonpersistent_bodies_excluded = plan.nonpersistent_bodies_excluded;
    if (auto it = plan.snapshot_versions.find(only);
        it != plan.snapshot_versions.end()) {
      restricted.dirty_chunks.push_back(only);
      restricted.snapshot_versions[only] = it->second;
    }
    plan = restricted;
  }
  bool committed = false;
  struct AbortGuard {
    PhysicsWorld& physics;
    bool& committed;
    ~AbortGuard() {
      if (!committed) physics.abort_physics_save();
    }
  } abort_guard{physics, committed};

  auto finish_abort = [&](Error error) -> Result<CombinedSaveReport> {
    if (physics_report.capture_ms == 0.0) {
      physics_report.capture_ms = elapsed_ms(tx_started);
    }
    if (options.partial_report != nullptr) {
      *options.partial_report = physics_report;
    }
    // WF-M5-009 persistence-cost intake (after the transaction;
    // never inside the capture/write path).
    PersistenceObservation observation;
    observation.is_save = true;
    observation.ok = false;
    observation.error_code = error.code;
    observation.total_ms = elapsed_ms(tx_started);
    observation.capture_ms = physics_report.capture_ms;
    observation.write_ms = physics_report.write_ms;
    observation.bytes_written = physics_report.bytes_written;
    observation.descriptor_bytes = physics_report.shape_descriptor_bytes;
    observation.discarded_teleports = physics_report.pending_teleport_commits_at_save;
    observation.dirty_chunks_at_start = plan.dirty_chunks.size();
    physics.observatory().record_persistence(observation);
    return error;
  };
  auto cancelled = [&]() {
    return options.cancel != nullptr && options.cancel->load();
  };

  physics_report.pending_teleport_commits_at_save = plan.pending_teleport_commits;
  physics_report.nonpersistent_bodies_excluded = plan.nonpersistent_bodies_excluded;

  // --- Write set -------------------------------------------------------
  std::set<ChunkCoord> write_set;
  if (tx.single_chunk.has_value()) {
    write_set.insert(tx.single_chunk.value());
  } else {
    for (ChunkCoord coord : plan.dirty_chunks) {
      write_set.insert(coord);
    }
    // Clean chunks with state but no manifest entry still need a
    // first physics file; candidates are resident chunks and
    // chunks holding retained captured state.
    std::set<ChunkCoord> candidates(tx.resident_chunks.begin(), tx.resident_chunks.end());
    for (const auto& [coord, entry] : header.chunks) {
      (void)entry;
      candidates.insert(coord);
    }
    for (ChunkCoord coord : candidates) {
      if (write_set.count(coord) != 0) continue;
      auto it = header.chunks.find(coord);
      const bool has_entry = it != header.chunks.end() && it->second.has_physics_file();
      if (!has_entry && physics.has_captured_state(coord)) {
        write_set.insert(coord);
      }
    }
  }

  // --- Capture phase + depth-1 writer pipeline --------------------------
  DepthOneQueue<PhysicsWorld::PhysicsSaveSnapshot> queue;
  std::vector<WrittenChunk> written;
  written.reserve(write_set.size());
  std::mutex written_mutex;
  Error writer_error;
  FaultState fault_state;
  fault_state.faults = options.faults;
  fault_state.seam_hook = options.at_commit_point;
  std::uint64_t temp_counter = 0;
  const auto write_started = Clock::now();
  std::thread writer([&]() {
    PhysicsWorld::PhysicsSaveSnapshot snapshot;
    while (queue.pop(snapshot)) {
      struct DoneGuard {
        DepthOneQueue<PhysicsWorld::PhysicsSaveSnapshot>& queue;
        PhysicsWorld::PhysicsSaveSnapshot& snapshot;
        // Release the snapshot BEFORE signalling idle: the
        // loop variable would otherwise keep the previous
        // chunk's state alive while the producer captures the
        // next, doubling the resident snapshot working set
        // against the S21 bound.
        ~DoneGuard() {
          snapshot = PhysicsWorld::PhysicsSaveSnapshot{};
          queue.done();
        }
      } done_guard{queue, snapshot};
      if (!writer_error.ok()) {
        continue;  // drain so the producer never blocks forever
      }
      if (cancelled()) {
        writer_error = make_error(ErrorCode::Unavailable,
                                  "physics save cancelled by caller");
        continue;
      }
      auto serialized = serialize_chunk_state(*snapshot.state, salt_check,
                                              plan.snapshot_step);
      if (!serialized) {
        writer_error = serialized.error();
        continue;
      }
      const std::string prefix = "phys_" + std::to_string(snapshot.coord.cx) + "_" +
                                 std::to_string(snapshot.coord.cz) + "_";
      auto result = stream_write_content_named(physics_dir, prefix, serialized.value(),
                                               fault_state, temp_counter++);
      if (!result) {
        writer_error = result.error();
        continue;
      }
      WrittenChunk chunk;
      chunk.coord = snapshot.coord;
      chunk.digest_bytes = result.value().digest_bytes;
      chunk.bytes = result.value().bytes;
      chunk.kept_existing = result.value().kept_existing;
      chunk.bodies = snapshot.state->bodies.size();
      chunk.shape_hashes = referenced_hashes(*snapshot.state);
      {
        std::lock_guard<std::mutex> lock(written_mutex);
        written.push_back(std::move(chunk));
      }
      if (options.after_chunk_written) {
        options.after_chunk_written(snapshot.coord);
      }
    }
  });

  const auto capture_started = Clock::now();
  std::map<ChunkCoord, std::uint64_t>& commit_versions = plan.snapshot_versions;
  Error capture_error;
  for (ChunkCoord coord : write_set) {
    if (cancelled()) {
      capture_error = make_error(ErrorCode::Unavailable,
                                 "physics save cancelled by caller");
      break;
    }
    // Single-resident-snapshot discipline (S21): capture the
    // next chunk only after the writer finished the previous.
    queue.wait_idle();
    auto snapshot = physics.capture_save_snapshot(coord);
    if (!snapshot) {
      capture_error = snapshot.error();
      break;
    }
    // A clean chunk with no bodies and no existing entry needs
    // no physics file (nothing to persist).
    auto existing_it = header.chunks.find(coord);
    const bool has_entry =
        existing_it != header.chunks.end() && existing_it->second.has_physics_file();
    if (!physics.chunk_physics_dirty(coord) && !has_entry &&
        snapshot.value().state->bodies.empty() && !tx.single_chunk.has_value()) {
      continue;
    }
    commit_versions[coord] = snapshot.value().snapshot_version;
    queue.push(std::move(snapshot.value()));
  }
  physics_report.capture_ms = elapsed_ms(capture_started);
  // Post-snapshot interleave point (S22): the world may step and
  // mutate while the writer streams the immutable snapshots.
  if (capture_error.ok() && options.after_capture_phase) {
    options.after_capture_phase();
  }
  queue.close();
  writer.join();
  physics_report.write_ms = elapsed_ms(write_started);
  if (!capture_error.ok()) {
    return finish_abort(capture_error);
  }
  if (!writer_error.ok()) {
    return finish_abort(writer_error);
  }
  if (cancelled()) {
    return finish_abort(
        make_error(ErrorCode::Unavailable, "physics save cancelled by caller"));
  }

  if (options.at_commit_point) {
    options.at_commit_point(PhysicsSaveCommitPoint::ContentFilesWritten);
  }

  // --- Kept chunks: validate + collect referenced shapes -----------------
  struct KeptChunk {
    world::ChunkManifestEntry entry;
    std::size_t bodies = 0;
    std::vector<std::array<std::uint8_t, 32>> shape_hashes;
  };
  std::map<ChunkCoord, KeptChunk> kept;
  std::set<std::array<std::uint8_t, 32>> all_hashes;
  for (const WrittenChunk& chunk : written) {
    all_hashes.insert(chunk.shape_hashes.begin(), chunk.shape_hashes.end());
  }
  auto was_written = [&written](ChunkCoord coord) {
    return std::any_of(written.begin(), written.end(),
                       [coord](const WrittenChunk& c) { return c.coord == coord; });
  };
  for (const auto& [coord, entry] : header.chunks) {
    if (!entry.has_physics_file() || was_written(coord)) {
      continue;
    }
    const std::string path = fs::join_path(physics_dir, entry.physics_file);
    auto bytes = fs::read_binary_file(path);
    if (!bytes) {
      return finish_abort(make_error(
          ErrorCode::ParseError,
          "saved physics chunk file missing for chunk " + coord_label(coord) +
              ": " + path + " (cannot preserve corrupt referenced state)"));
    }
    if (world::sha256_hex(bytes.value().data(), bytes.value().size()) !=
        entry.physics_sha256) {
      return finish_abort(make_error(
          ErrorCode::ParseError,
          "saved physics chunk " + coord_label(coord) +
              " failed SHA-256 verification (cannot preserve corrupt "
              "referenced state)"));
    }
    auto parsed = parse_chunk_state(bytes.value());
    if (!parsed) {
      return finish_abort(parsed.error());
    }
    if (!(parsed.value().header.coord == coord)) {
      return finish_abort(make_error(
          ErrorCode::ParseError,
          "saved physics chunk file coordinate mismatch for chunk " +
              coord_label(coord)));
    }
    KeptChunk chunk;
    chunk.entry = entry;
    chunk.bodies = parsed.value().state.bodies.size();
    chunk.shape_hashes = referenced_hashes(parsed.value().state);
    all_hashes.insert(chunk.shape_hashes.begin(), chunk.shape_hashes.end());
    kept[coord] = std::move(chunk);
    if (options.at_commit_point) {
      options.at_commit_point(PhysicsSaveCommitPoint::KeptChunkValidated);
    }
  }

  // --- Descriptor table + per-chunk budgets ------------------------------
  std::vector<ShapeDesc> descs;
  descs.reserve(all_hashes.size());
  for (const auto& hash : all_hashes) {
    auto bytes = physics.descriptor_bytes_for_hash(hash);
    if (!bytes) {
      return finish_abort(bytes.error());
    }
    auto desc = parse_canonical_shape_bytes(bytes.value());
    if (!desc) {
      return finish_abort(desc.error());
    }
    descs.push_back(desc.value());
  }
  auto table = build_descriptor_table(descs, options.budgets);
  if (!table) {
    return finish_abort(table.error());
  }
  for (const WrittenChunk& chunk : written) {
    auto total =
        descriptor_bytes_for_hashes(table.value(), chunk.shape_hashes, options.budgets);
    if (!total) {
      return finish_abort(total.error());
    }
  }
  for (const auto& [coord, chunk] : kept) {
    (void)coord;
    auto total =
        descriptor_bytes_for_hashes(table.value(), chunk.shape_hashes, options.budgets);
    if (!total) {
      return finish_abort(total.error());
    }
  }
  for (const ShapeDescriptorEntry& entry : table.value()) {
    physics_report.shape_descriptor_bytes += entry.canonical_bytes.size() + 44;
  }

  // --- Physics header file ------------------------------------------------
  const bool have_physics_entries = !written.empty() || !kept.empty();
  if (have_physics_entries) {
    auto serialized = serialize_physics_header(physics.physics_header_info(salt_check),
                                               table.value(), options.budgets);
    if (!serialized) {
      return finish_abort(serialized.error());
    }
    auto result = stream_write_content_named(physics_dir, "phys_header_",
                                             serialized.value(), fault_state,
                                             temp_counter++);
    if (!result) {
      return finish_abort(result.error());
    }
    header.physics_header_file = result.value().file_name;
    header.physics_header_sha256 = result.value().sha256_hex;
    physics_report.bytes_written += result.value().bytes;
  } else {
    header.physics_header_file.clear();
    header.physics_header_sha256.clear();
  }

  // --- World chunk files + manifest merge ---------------------------------
  std::set<ChunkCoord> resident;
  if (tx.instance != nullptr) {
    if (tx.single_chunk.has_value()) {
      resident.insert(tx.single_chunk.value());
    } else if (!tx.resident_chunks.empty()) {
      resident.insert(tx.resident_chunks.begin(), tx.resident_chunks.end());
    } else {
      for (const world::WorldObject* object : tx.instance->all_objects()) {
        resident.insert(world::chunk_of(object->position));
      }
      for (ChunkCoord coord : tx.instance->dirty_chunks()) {
        resident.insert(coord);
      }
    }
    header.world_name = tx.instance->world_name();
    header.seed = tx.instance->seed();
    header.salt = tx.instance->salt();
    header.next_id_counter = tx.instance->next_id_counter();
    header.time = tx.instance->time().snapshot();

    const std::vector<ChunkCoord> dirty_list = tx.instance->dirty_chunks();
    const std::set<ChunkCoord> dirty(dirty_list.begin(), dirty_list.end());
    for (ChunkCoord coord : resident) {
      auto existing_it = header.chunks.find(coord);
      const bool must_write =
          tx.single_chunk.has_value() || dirty.count(coord) != 0 ||
          existing_it == header.chunks.end() || !existing_it->second.has_world_file();
      if (!must_write) {
        ++report.world.chunks_kept;
        continue;
      }
      auto entry = world::write_world_chunk_file(*tx.instance, tx.save_dir, coord,
                                                 report.world);
      if (!entry) {
        return finish_abort(entry.error());
      }
      if (existing_it != header.chunks.end()) {
        entry.value().physics_file = existing_it->second.physics_file;
        entry.value().physics_sha256 = existing_it->second.physics_sha256;
      }
      header.chunks[coord] = entry.value();
    }
  }

  // Physics manifest fields from this transaction.
  for (const WrittenChunk& chunk : written) {
    world::ChunkManifestEntry& entry = header.chunks[chunk.coord];
    entry.coord = chunk.coord;
    Sha256Digest digest;
    std::memcpy(digest.bytes, chunk.digest_bytes.data(), 32);
    const std::string hex = digest.hex();
    entry.physics_file = "phys_" + std::to_string(chunk.coord.cx) + "_" +
                         std::to_string(chunk.coord.cz) + "_" + hex.substr(0, 8) +
                         ".wfphys";
    entry.physics_sha256 = hex;
    if (chunk.kept_existing) {
      ++physics_report.chunks_kept;
    } else {
      ++physics_report.chunks_written;
    }
    physics_report.bytes_written += chunk.bytes;
    physics_report.bodies_saved += chunk.bodies;
  }
  physics_report.chunks_kept += kept.size();
  for (const auto& [coord, chunk] : kept) {
    (void)coord;
    physics_report.bodies_saved += chunk.bodies;
  }
  report.world.chunks_kept +=
      header.chunks.size() > resident.size() ? header.chunks.size() - resident.size() : 0;

  // --- Commit (design s.3.2 steps 5-7) --------------------------------------
  if (Status status = fs::sync_directory(physics_dir); !status) {
    return finish_abort(status.error());
  }
  if (Status status = fs::sync_directory(chunks_dir); !status) {
    return finish_abort(status.error());
  }
  if (options.at_commit_point) {
    options.at_commit_point(PhysicsSaveCommitPoint::ContentFilesSynced);
  }
  auto header_hook = [&options](world::SaveCommitPoint point) {
    if (!options.at_commit_point) return;
    switch (point) {
      case world::SaveCommitPoint::TempHeaderPersisted:
        options.at_commit_point(PhysicsSaveCommitPoint::TempHeaderPersisted);
        break;
      case world::SaveCommitPoint::HeaderReplaced:
        options.at_commit_point(PhysicsSaveCommitPoint::HeaderReplaced);
        break;
      case world::SaveCommitPoint::DirectoryPersisted:
        options.at_commit_point(PhysicsSaveCommitPoint::DirectoryPersisted);
        break;
    }
  };
  if (Status status =
          world::commit_world_save_header(tx.save_dir, header, header_hook);
      !status) {
    return finish_abort(status.error());
  }
  committed = true;
  if (Status status = physics.commit_physics_save(plan); !status) {
    return status.error();
  }
  if (tx.instance != nullptr) {
    for (ChunkCoord coord : resident) {
      tx.instance->clear_dirty(coord);
    }
  }
  std::size_t collected = 0;
  (void)world::collect_unreferenced_save_files(
      tx.save_dir, header, collected, [&options](std::size_t) {
        if (options.at_commit_point) {
          options.at_commit_point(PhysicsSaveCommitPoint::OrphanFileCollected);
        }
      });
  report.world.files_collected = collected;
  physics.note_physics_saved(physics_report.bytes_written,
                             physics_report.shape_descriptor_bytes);
  // WF-M5-009 persistence-cost intake (after commit; the
  // observation reads only the completed report and the written
  // chunk sizes, never the capture path).
  {
    PersistenceObservation observation;
    observation.is_save = true;
    observation.ok = true;
    observation.total_ms = elapsed_ms(tx_started);
    observation.capture_ms = physics_report.capture_ms;
    observation.write_ms = physics_report.write_ms;
    observation.bytes_written = physics_report.bytes_written;
    observation.descriptor_bytes = physics_report.shape_descriptor_bytes;
    observation.chunks_written = physics_report.chunks_written;
    observation.chunks_kept = physics_report.chunks_kept;
    observation.bodies_saved = physics_report.bodies_saved;
    observation.discarded_teleports = physics_report.pending_teleport_commits_at_save;
    observation.dirty_chunks_at_start = plan.dirty_chunks.size();
    std::uint64_t peak = 0;
    for (const WrittenChunk& chunk : written) {
      peak = std::max(peak, chunk.bytes);
    }
    observation.peak_snapshot_bytes = peak + 64u * 1024u;  // + stream buffer
    physics.observatory().record_persistence(observation);
  }
  return report;
}

// --- Load -----------------------------------------------------------------

struct StagedChunk {
  ChunkCoord coord{};
  PhysicsChunkState state;
  std::set<std::array<std::uint8_t, 32>> shape_hashes;
};

struct LoadStaging {
  std::vector<StagedChunk> surviving;
  std::vector<PhysicsChunkDrop> dropped;
  std::map<std::array<std::uint8_t, 32>, ShapeHandle> handles;
  std::size_t shapes_cooked = 0;
  std::uint64_t bytes_read = 0;
  bool physics_fresh = false;
  ParsedHeaderFile header_file;
};

Error chunk_failure(ChunkCoord coord, Error error) {
  error.message = "physics chunk " + coord_label(coord) + ": " + error.message;
  return error;
}

Result<LoadStaging> stage_physics_load(PhysicsWorld& physics,
                                       const std::string& save_dir,
                                       std::uint64_t expected_salt,
                                       const PhysicsLoadOptions& options,
                                       std::optional<ChunkCoord> only_chunk,
                                       PhysicsLoadReport& report) {
  const auto parse_started = Clock::now();
  report.tmp_leftovers = world::scan_save_tmp_leftovers(save_dir);
  auto header = world::read_world_save_header(save_dir);
  if (!header) {
    return header.error();
  }
  const world::WorldSaveHeader& data = header.value();
  report.migrated = data.migrated;
  report.format_version_found = data.schema_version;

  std::map<ChunkCoord, world::ChunkManifestEntry> entries;
  for (const auto& [coord, entry] : data.chunks) {
    if (!entry.has_physics_file()) continue;
    if (only_chunk.has_value() && !(coord == only_chunk.value())) continue;
    entries[coord] = entry;
  }
  LoadStaging staging;
  if (entries.empty() && data.physics_header_file.empty()) {
    if (only_chunk.has_value()) {
      return make_error(ErrorCode::NotFound,
                        "chunk " + coord_label(only_chunk.value()) +
                            " has no saved physics state");
    }
    staging.physics_fresh = true;
    report.parse_ms = elapsed_ms(parse_started);
    return staging;
  }
  if (only_chunk.has_value() && entries.empty()) {
    return make_error(ErrorCode::NotFound,
                      "chunk " + coord_label(only_chunk.value()) +
                          " has no saved physics state");
  }
  if (!entries.empty() && data.physics_header_file.empty()) {
    Error error = make_error(ErrorCode::ParseError,
                             "world save manifest references physics chunk "
                             "files but no physics header (corrupt by "
                             "definition)");
    if (!options.allow_partial_recovery) {
      return error;
    }
    for (const auto& [coord, entry] : entries) {
      (void)entry;
      staging.dropped.push_back(PhysicsChunkDrop{coord, error, 0});
    }
    staging.physics_fresh = true;
    report.parse_ms = elapsed_ms(parse_started);
    return staging;
  }
  if (entries.empty() && !data.physics_header_file.empty()) {
    return make_error(ErrorCode::ParseError,
                      "world save carries a physics header but no physics "
                      "chunk entries (identity-level inconsistency)");
  }

  // Physics header file: manifest hash first, then structural parse.
  const std::string physics_dir = fs::join_path(save_dir, "physics");
  const std::string header_path = fs::join_path(physics_dir, data.physics_header_file);
  auto header_bytes = fs::read_binary_file(header_path);
  if (!header_bytes) {
    return make_error(ErrorCode::ParseError,
                      "saved physics header file missing: " + header_path);
  }
  staging.bytes_read += header_bytes.value().size();
  if (world::sha256_hex(header_bytes.value().data(), header_bytes.value().size()) !=
      data.physics_header_sha256) {
    return make_error(ErrorCode::ParseError,
                      "saved physics header " + data.physics_header_file +
                          " failed SHA-256 verification against the manifest");
  }
  auto parsed_header = parse_physics_header(header_bytes.value(), options.budgets);
  if (!parsed_header) {
    return parsed_header.error();
  }
  staging.header_file = parsed_header.value();
  const PhysicsHeaderInfo& info = staging.header_file.info;
  if (info.salt_check != expected_salt) {
    return make_error(ErrorCode::InvalidArgument,
                      "saved physics salt check does not match the world salt "
                      "(save belongs to a different world lineage)");
  }
  if (info.dt_seconds < kMinStepSeconds || info.dt_seconds > kMaxStepSeconds ||
      !std::isfinite(info.dt_seconds)) {
    return make_error(ErrorCode::ParseError,
                      "saved physics dt_seconds is outside the supported "
                      "step range");
  }
  if (!std::isfinite(info.gravity_y)) {
    return make_error(ErrorCode::ParseError, "saved physics gravity is not finite");
  }
  if (Status status = validate_solver_settings(info.solver); !status) {
    return make_error(ErrorCode::ParseError,
                      "saved physics solver settings are invalid: " +
                          status.error().message);
  }
  report.format_version_found =
      static_cast<int>(staging.header_file.header.format_version);
  report.state_version_found =
      static_cast<int>(staging.header_file.header.state_version);
  if (staging.header_file.header.state_version <
      static_cast<std::uint32_t>(kPhysicsStateVersion)) {
    report.migrated = true;
  }
  std::map<std::array<std::uint8_t, 32>, const ShapeDescriptorEntry*> table_by_hash;
  for (const ShapeDescriptorEntry& entry : staging.header_file.descriptors) {
    table_by_hash[entry.content_hash] = &entry;
    if (entry.cook_version < kCollisionCookVersion) {
      report.shape_migrations.push_back(ShapeMigrationRecord{
          entry.content_hash, entry.cook_version, kCollisionCookVersion});
      report.migrated = true;
    }
  }

  // Per-chunk staging (ChunkCoord order; duplicates resolve to
  // the later chunk in coord order).
  std::unordered_set<BodyId, BodyIdHash> seen_ids;
  for (const auto& [coord, entry] : entries) {
    auto fail = [&](Error error, std::size_t bodies) -> std::optional<Error> {
      Error named = chunk_failure(coord, std::move(error));
      if (!options.allow_partial_recovery) {
        return named;
      }
      staging.dropped.push_back(PhysicsChunkDrop{coord, named, bodies});
      return std::nullopt;
    };
    const std::string path = fs::join_path(physics_dir, entry.physics_file);
    auto bytes = fs::read_binary_file(path);
    if (!bytes) {
      if (auto e = fail(make_error(ErrorCode::ParseError,
                                   "saved physics chunk file missing: " + path),
                        0)) {
        return e.value();
      }
      continue;
    }
    staging.bytes_read += bytes.value().size();
    if (world::sha256_hex(bytes.value().data(), bytes.value().size()) !=
        entry.physics_sha256) {
      // Best-effort dropped-body count from the fixed WFPH
      // header (body_count at offset 28) for the recovery
      // report; the file itself is rejected regardless.
      std::size_t peeked_bodies = 0;
      const std::vector<std::uint8_t>& raw = bytes.value();
      if (raw.size() >= 32 && raw[0] == 'W' && raw[1] == 'F' && raw[2] == 'P' &&
          raw[3] == 'H') {
        peeked_bodies = static_cast<std::size_t>(
            raw[28] | (raw[29] << 8) | (raw[30] << 16) |
            (static_cast<std::uint32_t>(raw[31]) << 24));
      }
      if (auto e = fail(make_error(ErrorCode::ParseError,
                                   "chunk file failed SHA-256 verification "
                                   "against the manifest"),
                        peeked_bodies)) {
        return e.value();
      }
      continue;
    }
    auto parsed = parse_chunk_state(bytes.value());
    if (!parsed) {
      if (auto e = fail(parsed.error(), 0)) return e.value();
      continue;
    }
    PhysicsChunkState state = parsed.value().state;
    const std::size_t body_count = state.bodies.size();
    if (parsed.value().header.state_version <
        static_cast<std::uint32_t>(kPhysicsStateVersion)) {
      // Chunk-level record migration (v1/v2 -> v3 at restore)
      // is a migration event the report must surface.
      report.migrated = true;
    }
    if (!(parsed.value().header.coord == coord)) {
      if (auto e = fail(make_error(ErrorCode::ParseError,
                                   "chunk file coordinate does not match the "
                                   "manifest entry"),
                        body_count)) {
        return e.value();
      }
      continue;
    }
    if (parsed.value().header.salt_check != expected_salt) {
      if (auto e = fail(make_error(ErrorCode::ParseError,
                                   "chunk file salt check does not match the "
                                   "world salt"),
                        body_count)) {
        return e.value();
      }
      continue;
    }
    if (Status status = validate_physics_chunk_state(state); !status) {
      if (auto e = fail(status.error(), body_count)) return e.value();
      continue;
    }
    auto budget = chunk_descriptor_bytes(staging.header_file.descriptors, state,
                                         options.budgets, true);
    if (!budget) {
      if (auto e = fail(budget.error(), body_count)) return e.value();
      continue;
    }
    auto hashes = referenced_hashes(state);
    bool missing_descriptor = false;
    for (const auto& hash : hashes) {
      if (table_by_hash.find(hash) == table_by_hash.end()) {
        missing_descriptor = true;
        break;
      }
    }
    if (missing_descriptor) {
      if (auto e = fail(make_error(ErrorCode::NotFound,
                                   "chunk references a shape with no "
                                   "descriptor in the physics header"),
                        body_count)) {
        return e.value();
      }
      continue;
    }
    bool duplicate = false;
    for (const PhysicsBodyRecord& body : state.bodies) {
      if (seen_ids.count(body.id) != 0) {
        duplicate = true;
        break;
      }
    }
    if (duplicate) {
      if (auto e = fail(make_error(ErrorCode::AlreadyExists,
                                   "chunk carries a BodyId already staged "
                                   "from an earlier chunk (duplicate across "
                                   "the save)"),
                        body_count)) {
        return e.value();
      }
      continue;
    }
    for (const PhysicsBodyRecord& body : state.bodies) {
      seen_ids.insert(body.id);
    }
    StagedChunk staged;
    staged.coord = coord;
    staged.state = std::move(state);
    staged.shape_hashes.insert(hashes.begin(), hashes.end());
    staging.surviving.push_back(std::move(staged));
  }
  report.parse_ms = elapsed_ms(parse_started);

  // Freshness pre-checks mirroring install preconditions, so the
  // install phase cannot fail partway (all-or-nothing).
  for (const StagedChunk& staged : staging.surviving) {
    if (physics.has_captured_state(staged.coord)) {
      return make_error(ErrorCode::AlreadyExists,
                        "chunk " + coord_label(staged.coord) +
                            " already holds a retained captured physics "
                            "state");
    }
  }

  // Descriptor registration + bounded cook waits for shapes the
  // surviving chunks reference.
  std::set<std::array<std::uint8_t, 32>> needed_hashes;
  for (const StagedChunk& staged : staging.surviving) {
    needed_hashes.insert(staged.shape_hashes.begin(), staged.shape_hashes.end());
  }
  auto drop_referencing = [&](const std::array<std::uint8_t, 32>& hash,
                              Error error) {
    std::vector<StagedChunk> keep;
    for (StagedChunk& staged : staging.surviving) {
      if (staged.shape_hashes.count(hash) != 0) {
        staging.dropped.push_back(PhysicsChunkDrop{
            staged.coord, chunk_failure(staged.coord, error),
            staged.state.bodies.size()});
      } else {
        keep.push_back(std::move(staged));
      }
    }
    staging.surviving = std::move(keep);
  };
  const auto cook_started = Clock::now();
  const auto deadline = cook_started + std::chrono::duration<double>(
                                           options.cook_timeout_seconds);
  // Scheduling-level parallel recook (WF-M5-009 P3, TD-M5-002-04):
  // register every needed descriptor first so async cooks run
  // concurrently on the JobSystem, then wait for all of them
  // under the shared deadline. Cook output per shape is
  // schedule-independent (deterministic cook, S24), failure
  // semantics are unchanged (all-or-nothing returns the first
  // error in sorted-hash order; partial recovery drops the
  // referencing chunks per failed hash), and a synchronous
  // registry degenerates to the previous serial behavior
  // because registration cooks inline. No cook-internal
  // parallelism is introduced.
  struct PendingCook {
    std::array<std::uint8_t, 32> hash{};
    ShapeHandle handle = kInvalidShapeHandle;
    Error error;
    bool registered = false;
  };
  std::vector<PendingCook> pending;
  pending.reserve(needed_hashes.size());
  for (const auto& hash : needed_hashes) {
    PendingCook item;
    item.hash = hash;
    auto handle = physics.register_shape_descriptor(*table_by_hash[hash]);
    if (!handle) {
      item.error = handle.error();
    } else {
      item.handle = handle.value();
      item.registered = true;
      staging.handles[hash] = handle.value();
      ++report.shapes_registered;
    }
    pending.push_back(std::move(item));
  }
  bool fault_consumed = false;
  for (PendingCook& item : pending) {
    if (!item.registered) continue;
    if (options.faults.fail_next_cook_on_load && !fault_consumed) {
      fault_consumed = true;
      item.error = make_error(ErrorCode::Unavailable,
                              "shape cook failed on load (injected test "
                              "fault) for hash " +
                                  hash_label(item.hash));
      continue;
    }
    const double remaining =
        std::chrono::duration<double>(deadline - Clock::now()).count();
    if (remaining <= 0.0) {
      item.error = make_error(ErrorCode::Unavailable,
                              "shape cook wait exceeded the load timeout "
                              "for hash " +
                                  hash_label(item.hash));
      continue;
    }
    auto state = physics.wait_shape_ready(item.handle, remaining);
    if (!state) {
      item.error = state.error();
    } else if (state.value() != ShapeState::Ready) {
      item.error = make_error(ErrorCode::Unavailable,
                              "shape cook did not reach Ready (state " +
                                  std::string(to_string(state.value())) +
                                  ") for hash " + hash_label(item.hash));
    }
  }
  for (const PendingCook& item : pending) {
    if (item.error.ok()) {
      ++staging.shapes_cooked;
      continue;
    }
    if (!options.allow_partial_recovery) {
      return item.error;
    }
    drop_referencing(item.hash, item.error);
  }
  report.cook_wait_ms = elapsed_ms(cook_started);
  report.shapes_cooked = staging.shapes_cooked;
  return staging;
}

// WF-M5-009 load-cost intake helpers (after the operation;
// never inside the parse/cook path).
void record_load_observation(PhysicsWorld& physics, const LoadStaging& staging,
                             const PhysicsLoadReport& report, double total_ms) {
  PersistenceObservation observation;
  observation.is_save = false;
  observation.ok = true;
  observation.total_ms = total_ms;
  observation.parse_ms = report.parse_ms;
  observation.cook_wait_ms = report.cook_wait_ms;
  observation.recook_ms = static_cast<std::uint64_t>(report.cook_wait_ms);
  observation.bytes_read = staging.bytes_read;
  observation.chunks_loaded = report.chunks_loaded;
  observation.chunks_dropped = report.dropped.size();
  observation.retained_chunks = report.chunks_loaded;
  observation.bodies_loaded = report.bodies_loaded;
  observation.shapes_cooked = report.shapes_cooked;
  physics.observatory().record_persistence(observation);
}

void record_load_failure(PhysicsWorld& physics, const Error& error) {
  PersistenceObservation observation;
  observation.is_save = false;
  observation.ok = false;
  observation.error_code = error.code;
  physics.observatory().record_persistence(observation);
}

Status install_staging(PhysicsWorld& physics, LoadStaging& staging,
                       bool apply_configuration, PhysicsLoadReport& report) {
  const auto install_started = std::chrono::steady_clock::now();
  if (staging.physics_fresh) {
    report.dropped = staging.dropped;
    physics.note_physics_loaded(staging.bytes_read, staging.dropped.size());
    record_load_observation(physics, staging, report, elapsed_ms(install_started));
    return ok_status();
  }
  if (apply_configuration) {
    if (Status status =
            physics.apply_loaded_physics_configuration(staging.header_file.info);
        !status) {
      return status;
    }
  }
  for (StagedChunk& staged : staging.surviving) {
    for (PhysicsBodyRecord& body : staged.state.bodies) {
      if (shape_referenced(body)) {
        auto it = staging.handles.find(body.shape.content_hash);
        if (it != staging.handles.end()) {
          body.shape = it->second;
        }
      }
    }
    report.bodies_loaded += staged.state.bodies.size();
    if (Status status = physics.install_loaded_chunk_state(std::move(staged.state));
        !status) {
      return status;
    }
    ++report.chunks_loaded;
  }
  report.dropped = staging.dropped;
  physics.note_physics_loaded(staging.bytes_read, staging.dropped.size());
  record_load_observation(physics, staging, report, elapsed_ms(install_started));
  return ok_status();
}

}  // namespace

Result<CombinedSaveReport> save_world_and_physics(
    world::WorldInstance& instance, PhysicsWorld& physics,
    const std::string& save_dir, const std::vector<ChunkCoord>& resident_chunks,
    const PhysicsSaveOptions& options) {
  if (!instance.loaded()) {
    return make_error(ErrorCode::ShutDown,
                      "cannot save an unloaded world instance");
  }
  return run_save_tx(SaveTx{physics, &instance, save_dir, resident_chunks,
                            std::nullopt, options});
}

Result<CombinedSaveReport> save_chunk_and_physics(
    world::WorldInstance& instance, PhysicsWorld& physics,
    const std::string& save_dir, ChunkCoord coord,
    const PhysicsSaveOptions& options) {
  if (!instance.loaded()) {
    return make_error(ErrorCode::ShutDown,
                      "cannot save a chunk of an unloaded instance");
  }
  return run_save_tx(
      SaveTx{physics, &instance, save_dir, {}, coord, options});
}

Result<PhysicsSaveReport> save_physics(PhysicsWorld& physics,
                                       const std::string& save_dir,
                                       const PhysicsSaveOptions& options) {
  auto combined = run_save_tx(SaveTx{physics, nullptr, save_dir, {}, std::nullopt, options});
  if (!combined) {
    return combined.error();
  }
  return combined.value().physics;
}

Result<PhysicsSaveReport> save_chunk_physics(PhysicsWorld& physics,
                                             const std::string& save_dir,
                                             ChunkCoord coord,
                                             const PhysicsSaveOptions& options) {
  auto combined = run_save_tx(SaveTx{physics, nullptr, save_dir, {}, coord, options});
  if (!combined) {
    return combined.error();
  }
  return combined.value().physics;
}

Status load_physics(PhysicsWorld& physics, const std::string& save_dir,
                    std::uint64_t expected_salt, const PhysicsLoadOptions& options,
                    PhysicsLoadReport* report) {
  PhysicsLoadReport local_report;
  PhysicsLoadReport& out = report != nullptr ? *report : local_report;
  out = PhysicsLoadReport{};
  if (physics.body_count() != 0 || physics.stats().captured_store_entries != 0 ||
      physics.step_index() != 0) {
    return make_error(ErrorCode::AlreadyExists,
                      "physics load requires a fresh PhysicsWorld (no "
                      "bodies, empty captured store, step 0)");
  }
  auto staging = stage_physics_load(physics, save_dir, expected_salt, options,
                                    std::nullopt, out);
  if (!staging) {
    record_load_failure(physics, staging.error());
    return staging.error();
  }
  Status installed = install_staging(physics, staging.value(), true, out);
  if (!installed) record_load_failure(physics, installed.error());
  return installed;
}

Status load_chunk_physics(PhysicsWorld& physics, const std::string& save_dir,
                          ChunkCoord coord, std::uint64_t expected_salt,
                          const PhysicsLoadOptions& options,
                          PhysicsLoadReport* report) {
  PhysicsLoadReport local_report;
  PhysicsLoadReport& out = report != nullptr ? *report : local_report;
  out = PhysicsLoadReport{};
  auto staging = stage_physics_load(physics, save_dir, expected_salt, options,
                                    coord, out);
  if (!staging) {
    record_load_failure(physics, staging.error());
    return staging.error();
  }
  Status installed = install_staging(physics, staging.value(), false, out);
  if (!installed) record_load_failure(physics, installed.error());
  return installed;
}

Status stage_saved_physics_for_activation(PhysicsWorld& physics,
                                          const std::string& save_dir,
                                          std::uint64_t expected_salt,
                                          const std::vector<ChunkCoord>& coords,
                                          const PhysicsLoadOptions& options,
                                          PhysicsLoadReport* report) {
  PhysicsLoadReport aggregate;
  for (ChunkCoord coord : coords) {
    if (physics.has_captured_state(coord)) {
      continue;
    }
    PhysicsLoadReport chunk_report;
    Status status =
        load_chunk_physics(physics, save_dir, coord, expected_salt, options,
                           &chunk_report);
    if (!status) {
      if (status.error().code == ErrorCode::NotFound) {
        continue;  // generation fallback
      }
      return status;
    }
    aggregate.chunks_loaded += chunk_report.chunks_loaded;
    aggregate.bodies_loaded += chunk_report.bodies_loaded;
    aggregate.shapes_registered += chunk_report.shapes_registered;
    aggregate.shapes_cooked += chunk_report.shapes_cooked;
    aggregate.dropped.insert(aggregate.dropped.end(),
                             chunk_report.dropped.begin(),
                             chunk_report.dropped.end());
    aggregate.shape_migrations.insert(aggregate.shape_migrations.end(),
                                      chunk_report.shape_migrations.begin(),
                                      chunk_report.shape_migrations.end());
    aggregate.migrated = aggregate.migrated || chunk_report.migrated;
    aggregate.parse_ms += chunk_report.parse_ms;
    aggregate.cook_wait_ms += chunk_report.cook_wait_ms;
  }
  if (report != nullptr) {
    *report = aggregate;
  }
  return ok_status();
}

Result<CombinedLoadResult> load_world_and_physics(
    const std::string& save_dir, PhysicsWorldConfig physics_config,
    const PhysicsLoadOptions& options, world::LoadReport* world_report,
    PhysicsLoadReport* physics_report) {
  auto instance = world::load_world(save_dir, world_report);
  if (!instance) {
    return instance.error();
  }
  physics_config.terrain_body_id_salt =
      terrain_body_id_salt_for_world(instance.value()->salt());
  auto physics = PhysicsWorld::create(physics_config);
  if (!physics) {
    return physics.error();
  }
  if (Status status = load_physics(*physics.value(), save_dir,
                                   instance.value()->salt(), options,
                                   physics_report);
      !status) {
    return status.error();
  }
  CombinedLoadResult result;
  result.instance = std::move(instance.value());
  result.physics = std::move(physics.value());
  return result;
}

void bind_physics_persistence(world::WorldPartition& partition,
                              world::WorldInstance& instance, PhysicsWorld& physics,
                              std::string save_dir, PhysicsSaveOptions options) {
  partition.set_dirty_hooks(
      [&instance, &physics](ChunkCoord coord) {
        return instance.chunk_dirty(coord) || physics.chunk_physics_dirty(coord) ||
               physics.has_unsaved_captured_state(coord);
      },
      [&instance, &physics, save_dir, options](ChunkCoord coord) -> Status {
        auto result =
            save_chunk_and_physics(instance, physics, save_dir, coord, options);
        return result ? ok_status() : result.error();
      });
}

}  // namespace wf::physics
