// World save tests (WF-M4-003): round-trip fidelity, incremental
// saves (only dirty chunks rewrite), unloaded-chunk state retention,
// corruption rejection (checksum/parse), interrupted-save leftovers,
// v0 migration, time/counter lineage, single-chunk save/load.

#include <chrono>
#include <string>
#include <vector>

#include "catch_amalgamated.hpp"
#include "weftforge/core/filesystem.h"
#include "weftforge/world/world_save.h"

using namespace wf::world;

namespace {

std::string make_save_dir() {
  auto dir = wf::fs::make_temp_directory("wf_world_save");
  REQUIRE(dir.ok());
  return dir.value();
}

std::string chunk_file_bytes(const std::string& save_dir, const ChunkManifestEntry& entry) {
  auto text = wf::fs::read_text_file(
      wf::fs::join_path(wf::fs::join_path(save_dir, "chunks"), entry.file));
  REQUIRE(text.ok());
  return text.value();
}

}  // namespace

TEST_CASE("sha256 matches known vectors", "[unit][world]") {
  REQUIRE(sha256_hex("") ==
          "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
  REQUIRE(sha256_hex("abc") ==
          "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
}

TEST_CASE("world save round-trips objects, state, time and id lineage", "[unit][world]") {
  const std::string dir = make_save_dir();
  auto instance = WorldInstance::create("harbor", 1234);
  auto a = instance->create_object(WorldPosition{10.0, 3.0, -20.0});
  auto b = instance->create_object(WorldPosition{700.0, 0.0, 900.0});
  auto transient = instance->create_object(WorldPosition{5.0, 0.0, 5.0}, kObjectNone);
  REQUIRE(a.ok());
  REQUIRE(b.ok());
  REQUIRE(transient.ok());
  REQUIRE(instance->set_state(a.value(), "switch", "on").ok());
  REQUIRE(instance->set_state(b.value(), "container", "3x rope").ok());
  REQUIRE(instance->time().set_game_rate(24.0, 2.0).ok());
  instance->time().advance(100.0);

  const auto started = std::chrono::steady_clock::now();
  auto saved = save_world(*instance, dir);
  const double save_ms =
      std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started)
          .count();
  REQUIRE(saved.ok());
  // Three resident chunks: (0,-1), (1,1), and the transient-only (0,0),
  // which is written as an explicit empty chunk.
  REQUIRE(saved.value().chunks_written == 3);
  REQUIRE(save_ms < 1000.0);  // ADR-0006 latency criterion (test-scale)
  instance->clear_all_dirty();
  instance->unload();

  LoadReport report;
  auto loaded = load_world(dir, &report);
  REQUIRE(loaded.ok());
  REQUIRE(report.chunks_loaded == 3);
  REQUIRE(report.objects_loaded == 2);  // transient object excluded
  REQUIRE(report.tmp_leftovers.empty());

  const WorldObject* ra = loaded.value()->find_object(a.value());
  REQUIRE(ra != nullptr);
  REQUIRE(ra->position == WorldPosition{10.0, 3.0, -20.0});
  REQUIRE(ra->state.at("switch") == "on");
  const WorldObject* rb = loaded.value()->find_object(b.value());
  REQUIRE(rb != nullptr);
  REQUIRE(rb->state.at("container") == "3x rope");
  REQUIRE(loaded.value()->find_object(transient.value()) == nullptr);

  // Time and ID lineage survive.
  // 2 s ramp 12->24 (avg 18) + 98 s at 24 = 36 + 2352.
  REQUIRE(loaded.value()->time().game_seconds() == Catch::Approx(2388.0));
  REQUIRE(loaded.value()->time().target_rate(ClockDomain::Game) == Catch::Approx(24.0));
  auto c = loaded.value()->create_object(WorldPosition{0.0, 0.0, 0.0});
  REQUIRE(c.ok());
  REQUIRE(c.value().low > b.value().low);
  REQUIRE(c.value().high == a.value().high);
}

TEST_CASE("incremental save rewrites only dirty chunks", "[unit][world]") {
  const std::string dir = make_save_dir();
  auto instance = WorldInstance::create("incremental", 5);
  auto a = instance->create_object(WorldPosition{10.0, 0.0, 10.0});
  auto b = instance->create_object(WorldPosition{600.0, 0.0, 10.0});
  REQUIRE(a.ok());
  REQUIRE(b.ok());
  REQUIRE(save_world(*instance, dir).ok());
  instance->clear_all_dirty();

  auto manifest_before = read_chunk_manifest(dir);
  REQUIRE(manifest_before.ok());
  std::string bytes_b_before;
  for (const auto& entry : manifest_before.value()) {
    if (entry.coord == ChunkCoord{1, 0}) bytes_b_before = chunk_file_bytes(dir, entry);
  }
  REQUIRE(!bytes_b_before.empty());

  REQUIRE(instance->set_state(a.value(), "door", "open").ok());
  auto second = save_world(*instance, dir);
  REQUIRE(second.ok());
  REQUIRE(second.value().chunks_written == 1);
  REQUIRE(second.value().chunks_kept == 1);

  auto manifest_after = read_chunk_manifest(dir);
  REQUIRE(manifest_after.ok());
  for (const auto& entry : manifest_after.value()) {
    if (entry.coord == ChunkCoord{1, 0}) {
      REQUIRE(chunk_file_bytes(dir, entry) == bytes_b_before);  // untouched
    }
  }
}

TEST_CASE("unloaded chunk state survives saves that never load it", "[unit][world]") {
  const std::string dir = make_save_dir();
  auto full = WorldInstance::create("retention", 9);
  auto a = full->create_object(WorldPosition{10.0, 0.0, 10.0});
  auto b = full->create_object(WorldPosition{600.0, 0.0, 10.0});
  REQUIRE(a.ok());
  REQUIRE(b.ok());
  REQUIRE(full->set_state(b.value(), "quest", "done").ok());
  REQUIRE(save_world(*full, dir).ok());

  // A fresh instance loads only chunk (0,0), edits it, saves with
  // residency limited to that chunk. Chunk (1,0) must be retained.
  auto partial = WorldInstance::create_restored("retention", 9, full->salt(),
                                                full->next_id_counter());
  REQUIRE(load_chunk(*partial, dir, ChunkCoord{0, 0}).ok());
  REQUIRE(partial->object_count() == 1);
  REQUIRE(partial->set_state(a.value(), "door", "open").ok());
  auto saved = save_world(*partial, dir, {ChunkCoord{0, 0}});
  REQUIRE(saved.ok());

  auto reloaded = load_world(dir);
  REQUIRE(reloaded.ok());
  const WorldObject* rb = reloaded.value()->find_object(b.value());
  REQUIRE(rb != nullptr);
  REQUIRE(rb->state.at("quest") == "done");
  const WorldObject* ra = reloaded.value()->find_object(a.value());
  REQUIRE(ra != nullptr);
  REQUIRE(ra->state.at("door") == "open");
}

TEST_CASE("corrupt saves are rejected by name and old saves stay intact", "[unit][world]") {
  const std::string dir = make_save_dir();
  auto instance = WorldInstance::create("corrupt", 3);
  REQUIRE(instance->create_object(WorldPosition{1.0, 0.0, 1.0}).ok());
  REQUIRE(save_world(*instance, dir).ok());

  // Flip chunk content: checksum must catch it.
  auto manifest = read_chunk_manifest(dir);
  REQUIRE(manifest.ok());
  const std::string chunk_path = wf::fs::join_path(
      wf::fs::join_path(dir, "chunks"), manifest.value().front().file);
  auto bytes = wf::fs::read_text_file(chunk_path);
  REQUIRE(bytes.ok());
  std::string corrupted = bytes.value();
  corrupted[corrupted.size() / 2] = corrupted[corrupted.size() / 2] == '0' ? '1' : '0';
  REQUIRE(wf::fs::write_text_file_atomic(chunk_path, corrupted).ok());
  auto loaded = load_world(dir);
  REQUIRE(!loaded.ok());
  REQUIRE(loaded.error().code == wf::ErrorCode::ChecksumMismatch);

  // Restore, then corrupt the header JSON.
  REQUIRE(wf::fs::write_text_file_atomic(chunk_path, bytes.value()).ok());
  REQUIRE(load_world(dir).ok());
  REQUIRE(wf::fs::write_text_file_atomic(wf::fs::join_path(dir, "world.wfsave.json"),
                                         "{ not json")
              .ok());
  auto bad_header = load_world(dir);
  REQUIRE(!bad_header.ok());
  REQUIRE(bad_header.error().code == wf::ErrorCode::ParseError);

  // Missing save directory is a named NotFound, not a crash.
  auto missing = load_world(dir + "/does_not_exist");
  REQUIRE(!missing.ok());
}

TEST_CASE("interrupted save leftovers are reported, never adopted", "[unit][world]") {
  const std::string dir = make_save_dir();
  auto instance = WorldInstance::create("interrupt", 4);
  REQUIRE(instance->create_object(WorldPosition{1.0, 0.0, 1.0}).ok());
  REQUIRE(save_world(*instance, dir).ok());
  // Simulate a crashed save: a .tmp sibling with garbage.
  REQUIRE(wf::fs::write_text_file_atomic(wf::fs::join_path(dir, "world.wfsave.json.tmp"),
                                         "garbage")
              .ok());
  LoadReport report;
  auto loaded = load_world(dir, &report);
  REQUIRE(loaded.ok());
  REQUIRE(report.tmp_leftovers.size() == 1);
  REQUIRE(loaded.value()->object_count() == 1);
}

TEST_CASE("v0 saves migrate to v1 with default time", "[unit][world]") {
  const std::string dir = make_save_dir();
  REQUIRE(wf::fs::ensure_directory(wf::fs::join_path(dir, "chunks")).ok());
  // Hand-craft a v0 chunk file + header (no time block, no counts).
  WorldObject object;
  object.id = WorldObjectId{0xABCull, 7};
  object.position = WorldPosition{42.0, 1.0, 42.0};
  object.state["legacy"] = "yes";
  const std::string chunk_text =
      "{\"format\":\"weftforge-world-chunk\",\"schema_version\":0,\"cx\":0,\"cz\":0,"
      "\"objects\":[{\"id\":\"" +
      object.id.to_string() +
      "\",\"position\":[42.0,1.0,42.0],\"flags\":1,\"state\":{\"legacy\":\"yes\"}}]}";
  const std::string digest = sha256_hex(chunk_text);
  const std::string file = "chunk_0_0_" + digest.substr(0, 8) + ".json";
  REQUIRE(wf::fs::write_text_file_atomic(
              wf::fs::join_path(wf::fs::join_path(dir, "chunks"), file), chunk_text)
              .ok());
  const std::string header =
      "{\"format\":\"weftforge-world-save\",\"schema_version\":0,"
      "\"world_name\":\"legacy\",\"seed\":77,\"salt\":2748,\"next_id_counter\":8,"
      "\"chunks\":[{\"cx\":0,\"cz\":0,\"file\":\"" +
      file + "\",\"sha256\":\"" + digest + "\"}]}";
  REQUIRE(wf::fs::write_text_file_atomic(wf::fs::join_path(dir, "world.wfsave.json"), header)
              .ok());

  LoadReport report;
  auto loaded = load_world(dir, &report);
  REQUIRE(loaded.ok());
  REQUIRE(report.migrated);
  REQUIRE(report.schema_version_found == 0);
  REQUIRE(loaded.value()->time().game_rate() == Catch::Approx(12.0));
  const WorldObject* restored = loaded.value()->find_object(object.id);
  REQUIRE(restored != nullptr);
  REQUIRE(restored->state.at("legacy") == "yes");
  auto next = loaded.value()->create_object(WorldPosition{0.0, 0.0, 0.0});
  REQUIRE(next.ok());
  REQUIRE(next.value().low == 8);
}

TEST_CASE("single-chunk save/load supports streaming", "[unit][world]") {
  const std::string dir = make_save_dir();
  auto instance = WorldInstance::create("stream", 6);
  auto a = instance->create_object(WorldPosition{600.0, 0.0, 10.0});
  REQUIRE(a.ok());
  REQUIRE(save_chunk(*instance, dir, ChunkCoord{1, 0}).ok());

  auto other = WorldInstance::create_restored("stream", 6, instance->salt(),
                                              instance->next_id_counter());
  REQUIRE(load_chunk(*other, dir, ChunkCoord{1, 0}).ok());
  REQUIRE(other->find_object(a.value()) != nullptr);
  auto missing = load_chunk(*other, dir, ChunkCoord{5, 5});
  REQUIRE(!missing.ok());
  REQUIRE(missing.error().code == wf::ErrorCode::NotFound);
}
