#include "weftforge/world/world_save.h"

#include <algorithm>
#include <cmath>
#include <set>

#include "nlohmann/json.hpp"
#include "weftforge/core/filesystem.h"
#include "weftforge/core/sha256.h"

namespace wf::world {

namespace {

using nlohmann::json;

// WF-M6-002 (S21 exact-reserve reduction, GPT-approved):
// two-pass JSON serialization with exact capacity. Pass 1
// runs the nlohmann serializer into a counting adapter (no
// allocation) to obtain the exact output length; pass 2
// writes into a std::string reserved to that exact length,
// so the string never grows (MSVC 1.5x vs libstdc++ 2x
// growth-capacity divergence was the S21 dominant bucket
// delta). Both passes use the identical serializer settings
// as json::dump(2) (pretty, indent 2, space indent char,
// ensure_ascii=false, strict error handler), so output
// bytes, ordering, and error semantics are unchanged;
// byte equality with dump(2) is asserted by tests.
struct CountingAdapter final : nlohmann::detail::output_adapter_protocol<char> {
  std::size_t count = 0;
  void write_character(char) override { ++count; }
  void write_characters(const char*, std::size_t length) override { count += length; }
};

struct ReservedStringAdapter final : nlohmann::detail::output_adapter_protocol<char> {
  std::string& out;
  explicit ReservedStringAdapter(std::string& target) : out(target) {}
  void write_character(char c) override { out.push_back(c); }
  void write_characters(const char* s, std::size_t length) override {
    out.append(s, length);
  }
};

std::size_t json_dump2_size(const json& value) {
  auto counting = std::make_shared<CountingAdapter>();
  nlohmann::detail::serializer<json> serializer(counting, ' ');
  serializer.dump(value, true, false, 2);
  return counting->count;
}

std::string json_dump2_exact(const json& value) {
  std::string out;
  out.reserve(json_dump2_size(value));
  auto adapter = std::make_shared<ReservedStringAdapter>(out);
  nlohmann::detail::serializer<json> serializer(adapter, ' ');
  serializer.dump(value, true, false, 2);
  return out;
}

constexpr const char* kSaveFormat = "weftforge-world-save";
constexpr const char* kChunkFormat = "weftforge-world-chunk";
constexpr const char* kHeaderFile = "world.wfsave.json";
constexpr const char* kChunksDir = "chunks";
constexpr const char* kPhysicsDir = "physics";

std::string chunk_file_name(ChunkCoord coord, const std::string& sha256) {
  return "chunk_" + std::to_string(coord.cx) + "_" + std::to_string(coord.cz) + "_" +
         sha256.substr(0, 8) + ".json";
}

// Manifest file names are bare file names inside their directory;
// a name carrying a path separator or parent reference would let a
// hand-edited header point outside the save directory.
bool valid_manifest_file_name(const std::string& name) {
  if (name.empty() || name == "." || name == "..") {
    return false;
  }
  return name.find('/') == std::string::npos && name.find('\\') == std::string::npos;
}

bool valid_sha256_hex(const std::string& sha) {
  if (sha.size() != 64) {
    return false;
  }
  for (char c : sha) {
    const bool digit = c >= '0' && c <= '9';
    const bool lower = c >= 'a' && c <= 'f';
    if (!digit && !lower) {
      return false;
    }
  }
  return true;
}

json time_to_json(const TimeSnapshot& snapshot) {
  json clocks = json::array();
  for (const ClockSnapshot& clock : snapshot.clocks) {
    clocks.push_back({{"seconds", clock.seconds},
                      {"rate", clock.rate},
                      {"target_rate", clock.target_rate},
                      {"paused", clock.paused},
                      {"transition_from", clock.transition_from},
                      {"transition_elapsed", clock.transition_elapsed},
                      {"transition_duration", clock.transition_duration}});
  }
  return {{"clocks", clocks},
          {"simulation_accumulator", snapshot.simulation_accumulator},
          {"simulation_step", snapshot.simulation_step},
          {"simulation_steps_total", snapshot.simulation_steps_total},
          {"simulation_dropped", snapshot.simulation_dropped},
          {"start_year", snapshot.start_year}};
}

Result<TimeSnapshot> time_from_json(const json& node) {
  TimeSnapshot snapshot;
  if (!node.is_object() || !node.contains("clocks") || !node["clocks"].is_array() ||
      node["clocks"].size() != kClockDomainCount) {
    return make_error(ErrorCode::ParseError, "world save time block is malformed");
  }
  for (std::size_t i = 0; i < kClockDomainCount; ++i) {
    const json& clock = node["clocks"][i];
    ClockSnapshot& out = snapshot.clocks[i];
    out.seconds = clock.value("seconds", 0.0);
    out.rate = clock.value("rate", 1.0);
    out.target_rate = clock.value("target_rate", 1.0);
    out.paused = clock.value("paused", false);
    out.transition_from = clock.value("transition_from", out.rate);
    out.transition_elapsed = clock.value("transition_elapsed", 0.0);
    out.transition_duration = clock.value("transition_duration", 0.0);
  }
  snapshot.simulation_accumulator = node.value("simulation_accumulator", 0.0);
  snapshot.simulation_step = node.value("simulation_step", 1.0 / 60.0);
  snapshot.simulation_steps_total = node.value("simulation_steps_total", std::uint64_t{0});
  snapshot.simulation_dropped = node.value("simulation_dropped", 0.0);
  snapshot.start_year = node.value("start_year", 2026);
  return snapshot;
}

json chunk_to_json(ChunkCoord coord, const std::vector<const WorldObject*>& objects) {
  json entries = json::array();
  for (const WorldObject* object : objects) {
    json state = json::object();
    for (const auto& [key, value] : object->state) {
      state[key] = value;
    }
    entries.push_back({{"id", object->id.to_string()},
                       {"position", {object->position.x, object->position.y, object->position.z}},
                       {"flags", object->flags},
                       {"state", state}});
  }
  return {{"format", kChunkFormat},
          {"schema_version", kChunkSchemaVersion},
          {"cx", coord.cx},
          {"cz", coord.cz},
          {"objects", entries}};
}

Result<std::vector<WorldObject>> chunk_from_json(const json& node, ChunkCoord expected) {
  if (!node.is_object() || node.value("format", "") != kChunkFormat) {
    return make_error(ErrorCode::ParseError, "chunk file has wrong format tag");
  }
  const int version = node.value("schema_version", -1);
  if (version > kChunkSchemaVersion) {
    return make_error(ErrorCode::ParseError,
                      "chunk schema_version " + std::to_string(version) +
                          " is newer than supported " +
                          std::to_string(kChunkSchemaVersion));
  }
  if (node.value("cx", 0) != expected.cx || node.value("cz", 0) != expected.cz) {
    return make_error(ErrorCode::ParseError, "chunk file coordinate mismatch");
  }
  std::vector<WorldObject> objects;
  std::set<WorldObjectId> seen;
  for (const json& entry : node.value("objects", json::array())) {
    WorldObject object;
    if (!WorldObjectId::from_string(entry.value("id", ""), object.id)) {
      return make_error(ErrorCode::ParseError, "chunk object has malformed id");
    }
    if (!seen.insert(object.id).second) {
      return make_error(ErrorCode::ParseError,
                        "duplicate object id " + object.id.to_string() + " in chunk");
    }
    const json& position = entry.value("position", json::array());
    if (!position.is_array() || position.size() != 3) {
      return make_error(ErrorCode::ParseError,
                        "object " + object.id.to_string() + " has malformed position");
    }
    object.position = WorldPosition{position[0].get<double>(), position[1].get<double>(),
                                    position[2].get<double>()};
    if (!std::isfinite(object.position.x) || !std::isfinite(object.position.y) ||
        !std::isfinite(object.position.z)) {
      return make_error(ErrorCode::ParseError,
                        "object " + object.id.to_string() + " has non-finite position");
    }
    object.flags = entry.value("flags", kObjectPersistent);
    const json& state = entry.value("state", json::object());
    if (state.is_object()) {
      for (auto it = state.begin(); it != state.end(); ++it) {
        object.state[it.key()] = it.value().get<std::string>();
      }
    }
    objects.push_back(std::move(object));
  }
  return objects;
}

// v0 -> v1: v0 headers have no time block and chunk entries have no
// object_count. Fill defaults (fresh 12x time, counts recomputed).
void migrate_v0_to_v1(json& header) {
  if (!header.contains("time")) {
    TimeSystem fresh;
    header["time"] = time_to_json(fresh.snapshot());
  }
  header["schema_version"] = 1;
}

json header_to_json(const WorldSaveHeader& data) {
  json chunks = json::array();
  for (const auto& [coord, entry] : data.chunks) {
    json node = {{"cx", coord.cx}, {"cz", coord.cz}, {"object_count", entry.object_count}};
    if (entry.has_world_file()) {
      node["file"] = entry.file;
      node["sha256"] = entry.sha256;
    }
    if (entry.has_physics_file()) {
      node["physics_file"] = entry.physics_file;
      node["physics_sha256"] = entry.physics_sha256;
    }
    chunks.push_back(std::move(node));
  }
  json header = {{"format", kSaveFormat},
                 {"schema_version", kWorldSaveSchemaVersion},
                 {"world_name", data.world_name},
                 {"seed", data.seed},
                 {"salt", data.salt},
                 {"next_id_counter", data.next_id_counter},
                 {"time", time_to_json(data.time)},
                 {"chunks", chunks}};
  if (!data.physics_header_file.empty()) {
    header["physics"] = {{"file", data.physics_header_file},
                         {"sha256", data.physics_header_sha256}};
  }
  return header;
}

std::vector<const WorldObject*> persistent_objects_in(const WorldInstance& instance,
                                                      ChunkCoord coord) {
  std::vector<const WorldObject*> out;
  for (WorldObjectId id : instance.query_chunk(coord)) {
    const WorldObject* object = instance.find_object(id);
    if (object != nullptr && (object->flags & kObjectPersistent) != 0) {
      out.push_back(object);
    }
  }
  return out;
}

Result<std::vector<WorldObject>> read_chunk_file(const std::string& chunks_dir,
                                                 const ChunkManifestEntry& entry) {
  const std::string path = fs::join_path(chunks_dir, entry.file);
  auto text = fs::read_text_file(path);
  if (!text) {
    return make_error(ErrorCode::NotFound,
                      "saved chunk file missing for chunk (" +
                          std::to_string(entry.coord.cx) + "," +
                          std::to_string(entry.coord.cz) + "): " + path);
  }
  if (sha256_hex(text.value()) != entry.sha256) {
    return make_error(ErrorCode::ChecksumMismatch,
                      "saved chunk (" + std::to_string(entry.coord.cx) + "," +
                          std::to_string(entry.coord.cz) + ") failed SHA-256 verification");
  }
  json node = json::parse(text.value(), nullptr, false);
  if (node.is_discarded()) {
    return make_error(ErrorCode::ParseError, "saved chunk file is not valid JSON: " + path);
  }
  return chunk_from_json(node, entry.coord);
}

}  // namespace

std::string sha256_hex(const std::uint8_t* data, std::size_t size) {
  return wf::sha256(data, size).hex();
}

std::string sha256_hex(const std::string& data) {
  return sha256_hex(reinterpret_cast<const std::uint8_t*>(data.data()), data.size());
}

bool world_save_header_corrupt(const std::string& save_dir) {
  const std::string path = fs::join_path(save_dir, kHeaderFile);
  auto text = fs::read_text_file(path);
  if (!text) return false;  // missing/unreadable is not "corrupt JSON"
  json header = json::parse(text.value(), nullptr, false);
  return header.is_discarded() || !header.is_object();
}

Result<WorldSaveHeader> read_world_save_header(const std::string& save_dir) {
  const std::string path = fs::join_path(save_dir, kHeaderFile);
  auto text = fs::read_text_file(path);
  if (!text) {
    return text.error();
  }
  json header = json::parse(text.value(), nullptr, false);
  if (header.is_discarded() || !header.is_object()) {
    return make_error(ErrorCode::ParseError, "world save header is not valid JSON: " + path);
  }
  if (header.value("format", "") != kSaveFormat) {
    return make_error(ErrorCode::ParseError, "world save header has wrong format tag: " + path);
  }
  WorldSaveHeader data;
  data.schema_version = header.value("schema_version", -1);
  if (data.schema_version < 0 || data.schema_version > kWorldSaveSchemaVersion) {
    return make_error(ErrorCode::ParseError,
                      "world save schema_version " + std::to_string(data.schema_version) +
                          " is not supported (current " +
                          std::to_string(kWorldSaveSchemaVersion) + ")");
  }
  // schema_version keeps the version found on disk; `migrated`
  // records that an in-memory upgrade was applied.
  if (data.schema_version == 0) {
    migrate_v0_to_v1(header);
    data.migrated = true;
  }
  if (data.schema_version <= 1) {
    // v1 -> v2 is additive: physics fields are absent and default
    // to "no saved physics state". The upgrade is recorded; the
    // next save writes schema v2.
    data.migrated = true;
  }
  data.world_name = header.value("world_name", "");
  data.seed = header.value("seed", std::uint64_t{0});
  data.salt = header.value("salt", std::uint64_t{0});
  data.next_id_counter = header.value("next_id_counter", std::uint64_t{1});
  auto time = time_from_json(header.value("time", json::object()));
  if (!time) {
    return time.error();
  }
  data.time = time.value();
  for (const json& entry : header.value("chunks", json::array())) {
    ChunkManifestEntry manifest;
    manifest.coord = ChunkCoord{entry.value("cx", 0), entry.value("cz", 0)};
    manifest.file = entry.value("file", "");
    manifest.sha256 = entry.value("sha256", "");
    manifest.object_count = entry.value("object_count", std::size_t{0});
    manifest.physics_file = entry.value("physics_file", "");
    manifest.physics_sha256 = entry.value("physics_sha256", "");
    const bool world_pair = valid_manifest_file_name(manifest.file) &&
                            valid_sha256_hex(manifest.sha256);
    const bool physics_pair = valid_manifest_file_name(manifest.physics_file) &&
                              valid_sha256_hex(manifest.physics_sha256);
    const bool world_absent = manifest.file.empty() && manifest.sha256.empty();
    const bool physics_absent =
        manifest.physics_file.empty() && manifest.physics_sha256.empty();
    if (!((world_pair || world_absent) && (physics_pair || physics_absent) &&
          (world_pair || physics_pair))) {
      return make_error(ErrorCode::ParseError, "world save chunk manifest entry is malformed");
    }
    if (!data.chunks.emplace(manifest.coord, manifest).second) {
      return make_error(ErrorCode::ParseError, "duplicate chunk entry in world save manifest");
    }
  }
  if (header.contains("physics")) {
    const json& physics = header["physics"];
    if (!physics.is_object()) {
      return make_error(ErrorCode::ParseError, "world save physics header entry is malformed");
    }
    data.physics_header_file = physics.value("file", "");
    data.physics_header_sha256 = physics.value("sha256", "");
    if (!valid_manifest_file_name(data.physics_header_file) ||
        !valid_sha256_hex(data.physics_header_sha256)) {
      return make_error(ErrorCode::ParseError, "world save physics header entry is malformed");
    }
  }
  return data;
}

Status commit_world_save_header(
    const std::string& save_dir, const WorldSaveHeader& header,
    const std::function<void(SaveCommitPoint)>& at_commit_point) {
  if (Status status = fs::ensure_directory(save_dir); !status) {
    return status;
  }
  const std::string header_text = json_dump2_exact(header_to_json(header));
  // The single commit point (design s.3.2 steps 4-6): write the
  // temporary header, fsync it, atomically rename it over
  // world.wfsave.json, then persist the directory entry.
  const std::string final_path = fs::join_path(save_dir, kHeaderFile);
  // A1: unique temp name (pid+counter, ".tmp" suffix kept
  // for interrupted-save detection/GC) so concurrent saves
  // to the same directory cannot truncate each other.
  const std::string temp_path = fs::unique_temp_sibling_path(final_path);
  {
    auto writer = fs::BinaryFileWriter::create(temp_path);
    if (!writer) {
      return writer.error();
    }
    if (Status status = writer.value().write(
            reinterpret_cast<const std::uint8_t*>(header_text.data()), header_text.size());
        !status) {
      return status;
    }
    if (Status status = writer.value().sync(); !status) {
      return status;
    }
    if (Status status = writer.value().close(); !status) {
      return status;
    }
  }
  if (at_commit_point) at_commit_point(SaveCommitPoint::TempHeaderPersisted);
  if (Status status = fs::rename_file(temp_path, final_path); !status) {
    return status;
  }
  if (at_commit_point) at_commit_point(SaveCommitPoint::HeaderReplaced);
  if (Status status = fs::sync_directory(save_dir); !status) {
    return status;
  }
  if (at_commit_point) at_commit_point(SaveCommitPoint::DirectoryPersisted);
  return ok_status();
}

Result<ChunkManifestEntry> write_world_chunk_file(const WorldInstance& instance,
                                                  const std::string& save_dir,
                                                  ChunkCoord coord, SaveReport& report) {
  const std::string chunks_dir = fs::join_path(save_dir, kChunksDir);
  if (Status status = fs::ensure_directory(chunks_dir); !status) {
    return status.error();
  }
  const std::vector<const WorldObject*> objects = persistent_objects_in(instance, coord);
  const std::string content = json_dump2_exact(chunk_to_json(coord, objects));
  const std::string digest = sha256_hex(content);
  ChunkManifestEntry entry;
  entry.coord = coord;
  entry.file = chunk_file_name(coord, digest);
  entry.sha256 = digest;
  entry.object_count = objects.size();
  const std::string path = fs::join_path(chunks_dir, entry.file);
  if (!fs::file_exists(path)) {
    if (Status status = fs::write_text_file_atomic(path, content); !status) {
      return status.error();
    }
    report.bytes_written += content.size();
  }
  ++report.chunks_written;
  return entry;
}

Status collect_unreferenced_save_files(
    const std::string& save_dir, const WorldSaveHeader& header,
    std::size_t& collected,
    const std::function<void(std::size_t)>& after_file_collected) {
  collected = 0;
  std::set<std::string> referenced_chunks;
  std::set<std::string> referenced_physics;
  for (const auto& [coord, entry] : header.chunks) {
    (void)coord;
    if (entry.has_world_file()) {
      referenced_chunks.insert(entry.file);
    }
    if (entry.has_physics_file()) {
      referenced_physics.insert(entry.physics_file);
    }
  }
  if (!header.physics_header_file.empty()) {
    referenced_physics.insert(header.physics_header_file);
  }
  const std::string chunks_dir = fs::join_path(save_dir, kChunksDir);
  if (auto entries = fs::list_directory(chunks_dir); entries) {
    for (const std::string& name : entries.value()) {
      if (name.rfind("chunk_", 0) == 0 && referenced_chunks.count(name) == 0) {
        if (fs::remove_file(fs::join_path(chunks_dir, name)).ok()) {
          ++collected;
          if (after_file_collected) after_file_collected(collected);
        }
      }
    }
  }
  const std::string physics_dir = fs::join_path(save_dir, kPhysicsDir);
  if (auto entries = fs::list_directory(physics_dir); entries) {
    for (const std::string& name : entries.value()) {
      if (name.rfind("phys_", 0) == 0 && referenced_physics.count(name) == 0) {
        if (fs::remove_file(fs::join_path(physics_dir, name)).ok()) {
          ++collected;
          if (after_file_collected) after_file_collected(collected);
        }
      }
    }
  }
  // WF-M6-005 (design s.5.4): reclaim crash temp residue.
  // Temp names (.tmp suffix / .tmp_ prefix) are never
  // referenced by a committed header, and GC runs inside
  // the single save transaction for this directory, so no
  // live writer can own them here. Without this, residue
  // numbered past the next save's file count persisted
  // forever (identifiable via scan_save_tmp_leftovers but
  // never cleaned).
  for (const std::string& dir :
       {save_dir, chunks_dir, physics_dir}) {
    auto entries = fs::list_directory(dir);
    if (!entries) {
      continue;
    }
    for (const std::string& name : entries.value()) {
      const bool tmp_suffix = name.size() > 4 && name.substr(name.size() - 4) == ".tmp";
      const bool physics_tmp = name.rfind(".tmp_", 0) == 0;
      if ((tmp_suffix || physics_tmp) &&
          fs::remove_file(fs::join_path(dir, name)).ok()) {
        ++collected;
        if (after_file_collected) after_file_collected(collected);
      }
    }
  }
  return ok_status();
}

std::vector<std::string> scan_save_tmp_leftovers(const std::string& save_dir) {
  std::vector<std::string> out;
  for (const std::string& dir :
       {save_dir, fs::join_path(save_dir, kChunksDir), fs::join_path(save_dir, kPhysicsDir)}) {
    auto entries = fs::list_directory(dir);
    if (!entries) {
      continue;
    }
    for (const std::string& name : entries.value()) {
      const bool tmp_suffix = name.size() > 4 && name.substr(name.size() - 4) == ".tmp";
      const bool physics_tmp = name.rfind(".tmp_", 0) == 0;
      if (tmp_suffix || physics_tmp) {
        out.push_back(fs::join_path(dir, name));
      }
    }
  }
  return out;
}

Result<std::vector<ChunkManifestEntry>> read_chunk_manifest(const std::string& save_dir) {
  auto header = read_world_save_header(save_dir);
  if (!header) {
    return header.error();
  }
  std::vector<ChunkManifestEntry> out;
  for (const auto& [coord, entry] : header.value().chunks) {
    (void)coord;
    out.push_back(entry);
  }
  return out;
}

Result<SaveReport> save_world(const WorldInstance& instance, const std::string& save_dir,
                              const std::vector<ChunkCoord>& resident_chunks) {
  if (!instance.loaded()) {
    return make_error(ErrorCode::ShutDown, "cannot save an unloaded world instance");
  }
  if (Status status = fs::ensure_directory(save_dir); !status) {
    return status.error();
  }
  const std::string chunks_dir = fs::join_path(save_dir, kChunksDir);
  if (Status status = fs::ensure_directory(chunks_dir); !status) {
    return status.error();
  }

  WorldSaveHeader header;
  header.world_name = instance.world_name();
  header.seed = instance.seed();
  header.salt = instance.salt();
  header.next_id_counter = instance.next_id_counter();
  header.time = instance.time().snapshot();

  // Preserve manifest entries for chunks not resident in this save.
  std::set<ChunkCoord> resident(resident_chunks.begin(), resident_chunks.end());
  if (resident.empty()) {
    for (const WorldObject* object : instance.all_objects()) {
      resident.insert(chunk_of(object->position));
    }
    for (ChunkCoord coord : instance.dirty_chunks()) {
      resident.insert(coord);
    }
  }
  std::map<ChunkCoord, ChunkManifestEntry> existing_chunks;
  if (auto existing = read_world_save_header(save_dir); existing) {
    existing_chunks = existing.value().chunks;
    // A world-only save never drops physics state: the physics
    // header reference and per-chunk physics fields carry over.
    header.physics_header_file = existing.value().physics_header_file;
    header.physics_header_sha256 = existing.value().physics_header_sha256;
    for (const auto& [coord, entry] : existing_chunks) {
      if (resident.count(coord) == 0) {
        header.chunks[coord] = entry;
      }
    }
  }

  SaveReport report;
  const std::vector<ChunkCoord> dirty_list = instance.dirty_chunks();
  const std::set<ChunkCoord> dirty(dirty_list.begin(), dirty_list.end());
  for (ChunkCoord coord : resident) {
    auto existing = existing_chunks.find(coord);
    const bool must_write =
        dirty.count(coord) != 0 || existing == existing_chunks.end() ||
        !existing->second.has_world_file();
    if (!must_write) {
      header.chunks[coord] = existing->second;
      ++report.chunks_kept;
      continue;
    }
    auto entry = write_world_chunk_file(instance, save_dir, coord, report);
    if (!entry) {
      return entry.error();
    }
    // Preserve the chunk's physics fields across a world rewrite.
    if (existing != existing_chunks.end()) {
      entry.value().physics_file = existing->second.physics_file;
      entry.value().physics_sha256 = existing->second.physics_sha256;
    }
    header.chunks[coord] = entry.value();
  }
  report.chunks_kept += header.chunks.size() - resident.size();

  if (Status status = commit_world_save_header(save_dir, header); !status) {
    return status.error();
  }
  report.bytes_written += json_dump2_size(header_to_json(header));

  // Garbage-collect files no longer referenced (best effort: a
  // leftover file is harmless, a missing referenced file is not).
  std::size_t collected = 0;
  (void)collect_unreferenced_save_files(save_dir, header, collected);
  report.files_collected = collected;
  return report;
}

Result<SaveReport> save_chunk(const WorldInstance& instance, const std::string& save_dir,
                              ChunkCoord coord) {
  if (!instance.loaded()) {
    return make_error(ErrorCode::ShutDown, "cannot save a chunk of an unloaded instance");
  }
  if (Status status = fs::ensure_directory(save_dir); !status) {
    return status.error();
  }
  const std::string chunks_dir = fs::join_path(save_dir, kChunksDir);
  if (Status status = fs::ensure_directory(chunks_dir); !status) {
    return status.error();
  }
  WorldSaveHeader header;
  if (auto existing = read_world_save_header(save_dir); existing) {
    header = existing.value();
  }
  header.world_name = instance.world_name();
  header.seed = instance.seed();
  header.salt = instance.salt();
  header.next_id_counter = instance.next_id_counter();
  header.time = instance.time().snapshot();

  SaveReport report;
  auto entry = write_world_chunk_file(instance, save_dir, coord, report);
  if (!entry) {
    return entry.error();
  }
  if (auto existing = header.chunks.find(coord); existing != header.chunks.end()) {
    entry.value().physics_file = existing->second.physics_file;
    entry.value().physics_sha256 = existing->second.physics_sha256;
  }
  header.chunks[coord] = entry.value();
  if (Status status = commit_world_save_header(save_dir, header); !status) {
    return status.error();
  }
  report.bytes_written += json_dump2_size(header_to_json(header));
  return report;
}

Result<std::unique_ptr<WorldInstance>> load_world(const std::string& save_dir,
                                                  LoadReport* report) {
  auto header = read_world_save_header(save_dir);
  if (!header) {
    return header.error();
  }
  const WorldSaveHeader& data = header.value();
  if (report != nullptr) {
    report->schema_version_found = data.schema_version;
    report->migrated = data.migrated;
    report->tmp_leftovers = scan_save_tmp_leftovers(save_dir);
  }
  auto instance = WorldInstance::create_restored(data.world_name, data.seed, data.salt,
                                                 data.next_id_counter);
  if (Status status = instance->time().restore(data.time); !status) {
    return status.error();
  }
  const std::string chunks_dir = fs::join_path(save_dir, kChunksDir);
  std::size_t objects_loaded = 0;
  std::size_t chunks_loaded = 0;
  for (const auto& [coord, entry] : data.chunks) {
    if (!entry.has_world_file()) {
      continue;  // physics-only entry: world content unsaved
    }
    auto objects = read_chunk_file(chunks_dir, entry);
    if (!objects) {
      return objects.error();
    }
    ++chunks_loaded;
    for (const WorldObject& object : objects.value()) {
      if (chunk_of(object.position) != coord) {
        return make_error(ErrorCode::ParseError,
                          "object " + object.id.to_string() +
                              " is stored in the wrong chunk file");
      }
      if (Status status = instance->restore_object(object); !status) {
        return status.error();
      }
      ++objects_loaded;
    }
  }
  instance->clear_all_dirty();
  if (report != nullptr) {
    report->chunks_loaded = chunks_loaded;
    report->objects_loaded = objects_loaded;
  }
  return instance;
}

Status load_chunk(WorldInstance& instance, const std::string& save_dir, ChunkCoord coord) {
  auto header = read_world_save_header(save_dir);
  if (!header) {
    return header.error();
  }
  auto it = header.value().chunks.find(coord);
  if (it == header.value().chunks.end() || !it->second.has_world_file()) {
    return make_error(ErrorCode::NotFound,
                      "chunk (" + std::to_string(coord.cx) + "," + std::to_string(coord.cz) +
                          ") has no saved state");
  }
  auto objects = read_chunk_file(fs::join_path(save_dir, kChunksDir), it->second);
  if (!objects) {
    return objects.error();
  }
  for (const WorldObject& object : objects.value()) {
    if (chunk_of(object.position) != coord) {
      return make_error(ErrorCode::ParseError,
                        "object " + object.id.to_string() + " is stored in the wrong chunk file");
    }
    if (Status status = instance.restore_object(object); !status) {
      return status;
    }
  }
  instance.clear_dirty(coord);
  return ok_status();
}

}  // namespace wf::world
