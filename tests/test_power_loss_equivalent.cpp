// WEFTFORGE power-loss equivalent-interruption tests
// (WF-M6-017, TD-M5-008-01; design
// docs/design/POWER_LOSS_EQUIVALENT_TEST_DESIGN.md).
//
// Method C (write-journal / sector-prefix enumeration at
// the filesystem seam): real save-transaction directory
// states are captured at every commit point, then
// power-loss tears are enumerated over them (512 B
// truncations, zeroed sectors, stale-sector reverts, file
// drops, header-visibility subsets). Every enumerated
// state must classify as complete-old, complete-new, or
// named rejection (G1), with commit-point monotonicity
// (G2), tear detection (G3), rollback closure (G4) and
// reproducibility (G5). This proves the engine protocol
// layer under the filesystem semantics the design states;
// device FLUSH/FUA behavior stays NOT VERIFIED (the
// dm-log-writes main line is environment-blocked in this
// VM: /dev/mapper/control mknod not permitted; harness in
// tools/power_loss/dm_log_writes_harness.py).
//
// Evidence: when WF_POWER_LOSS_EVIDENCE names a path, a
// JSONL evidence chain is written there (per-state hash,
// corruption location, classification, rollback result).

#include "catch_amalgamated.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "weftforge/core/filesystem.h"
#include "weftforge/core/sha256.h"
#include "weftforge/physics/physics_save.h"
#include "weftforge/physics/physics_world.h"
#include "weftforge/world/world_instance.h"

namespace stdfs = std::filesystem;
using namespace wf;
using namespace wf::physics;
using namespace wf::world;
namespace wfs = wf::fs;

namespace {

constexpr std::uint64_t kSalt = 0xA11CE5ull;
constexpr std::uint64_t kSeed = 20261209ull;
constexpr std::uint64_t kGroundSalt = 0xFFFF0000ull;
const BodyId kBoxA{43, 1};
const BodyId kBoxB{43, 2};
constexpr const char* kHeaderFile = "world.wfsave.json";

PhysicsWorldConfig make_config() {
  PhysicsWorldConfig config;
  config.terrain_body_id_salt = terrain_body_id_salt_for_world(kSalt);
  return config;
}

ShapeHandle make_box(PhysicsWorld& physics) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Box;
  desc.half_extents = Vec3{0.5f, 0.5f, 0.5f};
  auto handle = physics.request_shape(desc);
  REQUIRE(handle.ok());
  auto state = physics.wait_shape_ready(handle.value(), 10.0);
  REQUIRE(state.ok());
  return handle.value();
}

ShapeHandle make_plane(PhysicsWorld& physics) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Plane;
  desc.plane_normal = Vec3{0.0f, 1.0f, 0.0f};
  desc.plane_offset = 0.0f;
  auto handle = physics.request_shape(desc);
  REQUIRE(handle.ok());
  auto state = physics.wait_shape_ready(handle.value(), 10.0);
  REQUIRE(state.ok());
  return handle.value();
}

void activate_chunk(PhysicsWorld& physics, ChunkCoord coord, std::uint64_t tag = 0) {
  REQUIRE(physics.activate_region(coord).ok());
  const ShapeHandle plane = make_plane(physics);
  BodyDesc ground;
  ground.id = BodyId{kGroundSalt,
                     tag * 100000ull +
                         static_cast<std::uint64_t>((coord.cx + 100) * 1000 + (coord.cz + 100))};
  ground.type = BodyType::Static;
  ground.position = WorldPosition{coord.cx * 500.0 + 250.0, 0.0, coord.cz * 500.0 + 250.0};
  ground.shape = plane;
  ground.collider_half_extents = Vec3{250.0f, 1.0f, 250.0f};
  ground.persistent = false;
  REQUIRE(physics.register_body(ground).ok());
  REQUIRE(physics.mark_region_static_ready(coord).ok());
}

struct ScenarioWorld {
  std::unique_ptr<WorldInstance> instance;
  std::unique_ptr<PhysicsWorld> physics;
};

ScenarioWorld make_scenario() {
  ScenarioWorld world;
  world.instance = WorldInstance::create("power-loss-test", kSeed, kSalt);
  auto created = PhysicsWorld::create(make_config());
  REQUIRE(created.ok());
  world.physics = std::move(created.value());
  activate_chunk(*world.physics, ChunkCoord{0, 0});
  activate_chunk(*world.physics, ChunkCoord{1, 0});
  const ShapeHandle box = make_box(*world.physics);
  BodyDesc a;
  a.id = kBoxA;
  a.type = BodyType::Dynamic;
  a.position = WorldPosition{250.0, 3.0, 250.0};
  a.shape = box;
  a.collider_half_extents = Vec3{0.5f, 0.5f, 0.5f};
  a.persistent = true;
  BodyDesc b = a;
  b.id = kBoxB;
  b.position = WorldPosition{750.0, 3.0, 250.0};
  REQUIRE(world.physics->register_body(a).ok());
  REQUIRE(world.physics->register_body(b).ok());
  return world;
}

using FileMap = std::map<std::string, std::vector<std::uint8_t>>;

FileMap snapshot_dir(const std::string& dir) {
  FileMap out;
  for (const auto& entry : stdfs::recursive_directory_iterator(dir)) {
    if (!entry.is_regular_file()) continue;
    const std::string relative =
        stdfs::relative(entry.path(), dir).generic_string();
    std::ifstream in(entry.path(), std::ios::binary);
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)),
                                    std::istreambuf_iterator<char>());
    out[relative] = std::move(bytes);
  }
  return out;
}

void materialize(const std::string& dir, const FileMap& files) {
  stdfs::remove_all(dir);
  stdfs::create_directories(dir);
  for (const auto& [relative, bytes] : files) {
    const stdfs::path path = stdfs::path(dir) / relative;
    stdfs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(reinterpret_cast<const char*>(bytes.data()),
              static_cast<std::streamsize>(bytes.size()));
  }
}

std::string state_hash(const FileMap& files) {
  Sha256Hasher hasher;
  for (const auto& [relative, bytes] : files) {
    hasher.update(relative.data(), relative.size());
    const std::uint64_t size = bytes.size();
    hasher.update(&size, sizeof(size));
    if (!bytes.empty()) hasher.update(bytes.data(), bytes.size());
  }
  return hasher.finish().hex();
}

enum class Classification { Old, New, Reject, Mixed };

const char* classification_name(Classification c) {
  switch (c) {
    case Classification::Old: return "old";
    case Classification::New: return "new";
    case Classification::Reject: return "reject";
    case Classification::Mixed: return "mixed";
  }
  return "unknown";
}

struct ClassifyResult {
  Classification classification = Classification::Reject;
  std::string error_code;
  std::string error_message;
};

ClassifyResult classify(const std::string& dir) {
  PhysicsLoadReport report;
  auto loaded = load_world_and_physics(dir, make_config(), {}, nullptr, &report);
  if (!loaded) {
    ClassifyResult out;
    out.classification = Classification::Reject;
    out.error_code = std::to_string(static_cast<int>(loaded.error().code));
    out.error_message = loaded.error().message;
    return out;
  }
  CombinedLoadResult result = std::move(loaded.value());
  activate_chunk(*result.physics, ChunkCoord{0, 0}, 20);
  activate_chunk(*result.physics, ChunkCoord{1, 0}, 20);
  auto ya = result.physics->body_state(kBoxA);
  auto yb = result.physics->body_state(kBoxB);
  if (!ya || !yb) {
    return {Classification::Reject, "body-missing", "box body missing after load"};
  }
  const bool is_old =
      std::abs(ya.value().position.y - 3.0) < 1e-9 && std::abs(yb.value().position.y - 3.0) < 1e-9;
  const bool is_new = ya.value().position.y < 1.0 && yb.value().position.y < 1.0;
  if (is_old && !is_new) return {Classification::Old, "", ""};
  if (is_new && !is_old) return {Classification::New, "", ""};
  return {Classification::Mixed, "", "loaded state is neither complete-old nor complete-new"};
}

struct EnumeratedState {
  std::string name;
  FileMap files;
  bool torn = false;
  std::string corruption;  // "path:kind@offset" or empty
};

const char* commit_point_name(PhysicsSaveCommitPoint point) {
  switch (point) {
    case PhysicsSaveCommitPoint::ContentFilesWritten: return "content_written";
    case PhysicsSaveCommitPoint::ContentFilesSynced: return "content_synced";
    case PhysicsSaveCommitPoint::TempHeaderPersisted: return "temp_header";
    case PhysicsSaveCommitPoint::HeaderReplaced: return "header_replaced";
    case PhysicsSaveCommitPoint::DirectoryPersisted: return "dir_persisted";
    case PhysicsSaveCommitPoint::OrphanFileCollected: return "gc";
    case PhysicsSaveCommitPoint::ContentWritePending: return "content_pending";
    case PhysicsSaveCommitPoint::ContentWriteInProgress: return "content_progress";
    case PhysicsSaveCommitPoint::ContentFileFlushed: return "content_flushed";
    case PhysicsSaveCommitPoint::KeptChunkValidated: return "kept_validation";
  }
  return "unknown";
}

std::string json_escape(const std::string& text) {
  std::string out;
  for (char c : text) {
    if (c == '"' || c == '\\') out += '\\';
    if (c == '\n') {
      out += "\\n";
      continue;
    }
    out += c;
  }
  return out;
}

}  // namespace

TEST_CASE("power-loss: sector-prefix enumeration keeps old/new/reject only",
          "[persistence][power-loss]") {
  auto dir_result = wfs::make_temp_directory("wf_power_loss");
  REQUIRE(dir_result.ok());
  const std::string save_dir = dir_result.value();
  const std::string case_dir = save_dir + "_case";
  wfs::register_temp_path(case_dir);

  ScenarioWorld world = make_scenario();
  const std::vector<ChunkCoord> chunks = {ChunkCoord{0, 0}, ChunkCoord{1, 0}};
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, save_dir, chunks).ok());
  const FileMap old_state = snapshot_dir(save_dir);
  REQUIRE(old_state.count(kHeaderFile) == 1);

  // Step until the boxes land, then save again, capturing
  // the directory at every commit point (real intermediate
  // states of the transaction).
  for (int i = 0; i < 90; ++i) world.physics->step_once();
  std::map<std::string, FileMap> node_states;
  PhysicsSaveOptions options;
  options.at_commit_point = [&](PhysicsSaveCommitPoint point) {
    node_states[commit_point_name(point)] = snapshot_dir(save_dir);
  };
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, save_dir, chunks, options)
              .ok());
  const FileMap new_state = snapshot_dir(save_dir);
  REQUIRE(new_state.at(kHeaderFile) != old_state.at(kHeaderFile));
  REQUIRE(node_states.size() >= 6);

  // Files that carry the new save (differ from old state).
  std::set<std::string> new_carrying;
  for (const auto& [path, bytes] : new_state) {
    const auto old_it = old_state.find(path);
    if (old_it == old_state.end() || old_it->second != bytes) new_carrying.insert(path);
  }
  REQUIRE(new_carrying.count(kHeaderFile) == 1);

  // ---- Enumerate states -------------------------------------------
  std::vector<EnumeratedState> states;
  std::set<std::string> seen_hashes;
  auto add_state = [&](std::string name, FileMap files, bool torn, std::string corruption) {
    const std::string hash = state_hash(files);
    if (!seen_hashes.insert(hash).second) return;
    states.push_back(EnumeratedState{std::move(name), std::move(files), torn,
                                     std::move(corruption)});
  };
  add_state("old", old_state, false, "");
  add_state("new", new_state, false, "");
  for (const auto& [point, files] : node_states) {
    add_state("node:" + point, files, false, "");
  }
  // Header-visibility subsets on the new state.
  {
    FileMap reverted = new_state;
    reverted[kHeaderFile] = old_state.at(kHeaderFile);
    add_state("new:header-reverted", reverted, true, std::string(kHeaderFile) + ":revert");
    FileMap dropped = new_state;
    dropped.erase(kHeaderFile);
    add_state("new:header-dropped", dropped, true, std::string(kHeaderFile) + ":drop");
  }
  // Sector tears over every node state and the new state.
  std::vector<std::pair<std::string, FileMap>> tear_bases;
  for (const auto& [point, files] : node_states) tear_bases.emplace_back("node:" + point, files);
  tear_bases.emplace_back("new", new_state);
  constexpr std::size_t kSector = 512;
  for (const auto& [base_name, base] : tear_bases) {
    for (const auto& [path, bytes] : base) {
      const auto old_it = old_state.find(path);
      const bool differs = old_it == old_state.end() || old_it->second != bytes;
      if (!differs) continue;
      // Truncations at sector prefixes.
      for (std::size_t cut = 0; cut < bytes.size(); cut += kSector) {
        FileMap torn = base;
        torn[path].resize(cut);
        add_state(base_name + ":truncate", torn, true,
                  path + ":truncate@" + std::to_string(cut));
      }
      // Zeroed sectors and stale-sector reverts.
      for (std::size_t sector = 0; sector * kSector < bytes.size(); ++sector) {
        const std::size_t begin = sector * kSector;
        const std::size_t end = std::min(begin + kSector, bytes.size());
        FileMap zeroed = base;
        std::fill(zeroed[path].begin() + static_cast<std::ptrdiff_t>(begin),
                  zeroed[path].begin() + static_cast<std::ptrdiff_t>(end), 0);
        add_state(base_name + ":zero-sector", zeroed, true,
                  path + ":zero@" + std::to_string(begin));
        if (old_it != old_state.end() && old_it->second.size() >= end) {
          FileMap reverted = base;
          std::copy(old_it->second.begin() + static_cast<std::ptrdiff_t>(begin),
                    old_it->second.begin() + static_cast<std::ptrdiff_t>(end),
                    reverted[path].begin() + static_cast<std::ptrdiff_t>(begin));
          add_state(base_name + ":stale-sector", reverted, true,
                    path + ":stale@" + std::to_string(begin));
        }
      }
      // Dropped file.
      FileMap dropped = base;
      dropped.erase(path);
      add_state(base_name + ":drop-file", dropped, true, path + ":drop");
    }
  }
  REQUIRE(states.size() > 100);

  // ---- Classify (G1/G2/G3) ---------------------------------------
  struct Outcome {
    std::string hash;
    Classification classification;
    std::string error_code;
  };
  auto run_classification = [&]() {
    std::vector<Outcome> outcomes;
    outcomes.reserve(states.size());
    for (const EnumeratedState& state : states) {
      materialize(case_dir, state.files);
      const ClassifyResult result = classify(case_dir);
      outcomes.push_back(Outcome{state_hash(state.files), result.classification,
                                 result.error_code});
      INFO("state " << state.name << " corruption " << state.corruption);
      // G1: never mixed, never silently corrupt.
      REQUIRE(result.classification != Classification::Mixed);
      // G2 rule A: without the new header bytes, never new.
      const auto header_it = state.files.find(kHeaderFile);
      const bool has_new_header =
          header_it != state.files.end() && header_it->second == new_state.at(kHeaderFile);
      if (!has_new_header) {
        REQUIRE(result.classification != Classification::New);
      }
      // G2 rule B: new header + every new-carrying file
      // byte-intact must load as new.
      bool intact_new = has_new_header;
      if (intact_new) {
        for (const std::string& path : new_carrying) {
          const auto it = state.files.find(path);
          if (it == state.files.end() || it->second != new_state.at(path)) {
            intact_new = false;
            break;
          }
        }
      }
      if (intact_new) {
        REQUIRE(result.classification == Classification::New);
      }
      // G3: a torn state may classify new only when the
      // tear touched no new-carrying file.
      if (state.torn && result.classification == Classification::New) {
        REQUIRE(intact_new);
      }
      // Untorn old/new anchors.
      if (state.name == "old") REQUIRE(result.classification == Classification::Old);
      if (state.name == "new") REQUIRE(result.classification == Classification::New);
      if (state.name == "node:header_replaced" || state.name == "node:dir_persisted") {
        REQUIRE(result.classification == Classification::New);
      }
      if (state.name == "node:content_synced" || state.name == "node:temp_header") {
        REQUIRE(result.classification == Classification::Old);
      }
    }
    return outcomes;
  };
  const std::vector<Outcome> outcomes = run_classification();
  std::size_t old_count = 0;
  std::size_t new_count = 0;
  std::size_t reject_count = 0;
  for (const Outcome& outcome : outcomes) {
    if (outcome.classification == Classification::Old) ++old_count;
    if (outcome.classification == Classification::New) ++new_count;
    if (outcome.classification == Classification::Reject) ++reject_count;
  }
  WARN("POWERLOSS states=" << states.size() << " old=" << old_count << " new=" << new_count
       << " reject=" << reject_count);
  REQUIRE(old_count > 0);
  REQUIRE(new_count > 0);
  REQUIRE(reject_count > 0);

  // ---- G4 rollback closure ----------------------------------------
  // Every reject state (capped sample) and every 10th
  // other state: a follow-up save must succeed, reload as
  // new, and leave exactly the new save's file set (GC
  // reclaims crash residue; no orphans, no tmp leftovers).
  std::size_t rollback_checked = 0;
  std::vector<std::string> rollback_records;
  for (std::size_t i = 0; i < states.size(); ++i) {
    const bool is_reject = outcomes[i].classification == Classification::Reject;
    if (!is_reject && i % 10 != 0) continue;
    if (is_reject && rollback_checked >= 60) continue;
    materialize(case_dir, states[i].files);
    ScenarioWorld fresh = make_scenario();
    for (int s = 0; s < 90; ++s) fresh.physics->step_once();
    auto saved = save_world_and_physics(*fresh.instance, *fresh.physics, case_dir, chunks);
    INFO("rollback state " << states[i].name << " corruption " << states[i].corruption
         << " save_error=" << (saved ? std::string("none") : saved.error().message));
    REQUIRE(saved.ok());
    const ClassifyResult reloaded = classify(case_dir);
    REQUIRE(reloaded.classification == Classification::New);
    const FileMap after = snapshot_dir(case_dir);
    std::set<std::string> after_files;
    for (const auto& [path, bytes] : after) after_files.insert(path);
    std::set<std::string> new_files;
    for (const auto& [path, bytes] : new_state) new_files.insert(path);
    REQUIRE(after_files == new_files);
    rollback_records.push_back(state_hash(states[i].files) + "->" + state_hash(after));
    ++rollback_checked;
  }
  REQUIRE(rollback_checked > 0);
  WARN("POWERLOSS rollback_checked=" << rollback_checked);

  // ---- G5 reproducibility -----------------------------------------
  const std::vector<Outcome> rerun = run_classification();
  REQUIRE(rerun.size() == outcomes.size());
  for (std::size_t i = 0; i < outcomes.size(); ++i) {
    REQUIRE(rerun[i].hash == outcomes[i].hash);
    REQUIRE(rerun[i].classification == outcomes[i].classification);
  }

  // ---- Evidence chain ---------------------------------------------
#if defined(_WIN32)
  char* evidence_env = nullptr;
  std::size_t evidence_env_len = 0;
  const bool have_evidence_env =
      _dupenv_s(&evidence_env, &evidence_env_len, "WF_POWER_LOSS_EVIDENCE") == 0 &&
      evidence_env != nullptr;
  const std::string evidence_path_str = have_evidence_env ? evidence_env : "";
  std::free(evidence_env);
#else
  const char* evidence_env_ptr = std::getenv("WF_POWER_LOSS_EVIDENCE");
  const bool have_evidence_env = evidence_env_ptr != nullptr;
  const std::string evidence_path_str = have_evidence_env ? evidence_env_ptr : "";
#endif
  if (have_evidence_env) {
    const char* evidence_path = evidence_path_str.c_str();
    std::ofstream evidence(evidence_path, std::ios::trunc);
    evidence << "{\"kind\":\"summary\",\"states\":" << states.size()
             << ",\"old\":" << old_count << ",\"new\":" << new_count
             << ",\"reject\":" << reject_count
             << ",\"rollback_checked\":" << rollback_checked
             << ",\"old_state_hash\":\"" << state_hash(old_state)
             << "\",\"new_state_hash\":\"" << state_hash(new_state) << "\"}\n";
    for (std::size_t i = 0; i < states.size(); ++i) {
      evidence << "{\"kind\":\"state\",\"name\":\"" << json_escape(states[i].name)
               << "\",\"hash\":\"" << outcomes[i].hash << "\",\"torn\":"
               << (states[i].torn ? "true" : "false") << ",\"corruption\":\""
               << json_escape(states[i].corruption) << "\",\"classification\":\""
               << classification_name(outcomes[i].classification) << "\",\"error_code\":\""
               << outcomes[i].error_code << "\"}\n";
    }
    for (const std::string& record : rollback_records) {
      evidence << "{\"kind\":\"rollback\",\"hashes\":\"" << record << "\"}\n";
    }
  }
}
