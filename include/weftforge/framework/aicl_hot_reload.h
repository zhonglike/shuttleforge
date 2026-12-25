#pragma once

// Shuttleforge AICL hot reload (2026-12-25, A2).
//
// Poll-based script file watching on top of the A1 bridge
// (aicl_runtime.h): poll() stats + reads the script file, decides
// "changed" by content hash (FNV-1a 64, non-cryptographic; mtime is
// recorded and reported but never authoritative — a touch with
// identical content does not reload, and a content change with the
// mtime forced back to the old value still reloads).
//
// Reload model: a changed file is first executed as a candidate on
// a NEW interpreter instance with NEWLY registered host bindings
// (fresh HostBindings; the A1 bridge re-registers every binding
// into fresh AICL globals per run). Only on success does the
// candidate replace the active interpreter/host/source and bump
// the version. On any failure (syntax / semantic / runtime /
// sandbox / validation) the candidate is discarded, the previous
// version stays active and executable via run_active(), and the
// result reports the named outcome + the interpreter's named
// error. Fixing the file (hash changes again) retries; polling an
// unchanged bad file does not retry-spam (NoChange).
//
// Entity state policy (named, default PreserveEntities):
//  - PreserveEntities: candidate runs against the live world, so
//    pre-existing entity handles stay valid and transforms are
//    continuous across reload. Before the candidate runs, alive
//    entities + their ScriptTransform are snapshotted; if the
//    candidate fails, transforms are restored and entities it
//    spawned are destroyed (its ENGINE_LOG lines are discarded
//    with the candidate host). Honest limit: an entity the failed
//    candidate DESTROYED cannot be resurrected with its original
//    generation — it is recreated with its snapshot transform
//    under a new handle and counted in
//    ReloadResult::unrestored_entities. Other component types and
//    hierarchy changes by a failed candidate are not rolled back.
//  - ResetEntities: candidate runs against a fresh world; on
//    success the fresh world replaces the old one, so old handles
//    are named-stale (AICL_STALE_ENTITY) afterwards. A fresh ECS
//    world would recycle generation 0 and an old handle could
//    alias a new entity, so the fresh world is seeded by
//    create/destroy cycles (epoch-count cycles over the old
//    world's alive index range) to push generations past any
//    handle alive in an earlier epoch. On candidate failure the fresh
//    world is discarded and the old world is untouched. The
//    policy applies to reloads replacing an active version; the
//    initial load adopts the current world either way, so the
//    engine may pre-spawn entities (via host()) that the first
//    script version references by packed handle.
//
// Scope limits (named, not papered over): polling only, no OS
// file watcher; whole-chunk rerun semantics (AICL globals do not
// persist across runs — entity/world state is the continuity);
// run_active() is plain execution, its mutations stand even if it
// throws; single-threaded, caller serializes (A1 multi-world
// limit applies); editor console is not part of this header.
// References from world()/host() are invalidated by a successful
// reload (host always replaced, world replaced under Reset) — do
// not cache them across poll().

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include "weftforge/framework/aicl_host.h"
#include "weftforge/framework/aicl_runtime.h"
#include "weftforge/framework/ecs.h"

namespace wf::aicl_host {

enum class EntityStatePolicy {
  PreserveEntities,  // default: world + handles survive reload
  ResetEntities,     // fresh world per successful reload, old
                     // handles named-stale afterwards
};

inline const char* entity_state_policy_name(EntityStatePolicy p) {
  switch (p) {
    case EntityStatePolicy::PreserveEntities:
      return "AICL_HOT_RELOAD_PRESERVE_ENTITIES";
    case EntityStatePolicy::ResetEntities:
      return "AICL_HOT_RELOAD_RESET_ENTITIES";
  }
  return "AICL_HOT_RELOAD_?";
}

enum class ReloadOutcome {
  NoChange,     // hash identical to active (touch) or to the last
                // attempted (bad) content; nothing executed
  Reloaded,     // candidate succeeded and replaced the active
                // version (also the initial load)
  RolledBack,   // candidate failed; previous version still active
  LoadFailed,   // candidate failed and no previous version exists
  FileMissing,  // script file not present; active version kept
  ReadFailed,   // script file present but unreadable; kept
};

inline const char* reload_outcome_name(ReloadOutcome o) {
  switch (o) {
    case ReloadOutcome::NoChange: return "AICL_HOT_RELOAD_NO_CHANGE";
    case ReloadOutcome::Reloaded: return "AICL_HOT_RELOAD_OK";
    case ReloadOutcome::RolledBack: return "AICL_HOT_RELOAD_ROLLED_BACK";
    case ReloadOutcome::LoadFailed: return "AICL_HOT_RELOAD_LOAD_FAILED";
    case ReloadOutcome::FileMissing: return "AICL_HOT_RELOAD_FILE_MISSING";
    case ReloadOutcome::ReadFailed: return "AICL_HOT_RELOAD_READ_FAILED";
  }
  return "AICL_HOT_RELOAD_?";
}

struct ReloadResult {
  ReloadOutcome outcome = ReloadOutcome::NoChange;
  AiclError error = AiclError::None;  // candidate error when failed
  std::string message;                // named outcome + detail
  std::uint64_t content_hash = 0;     // hash of file content seen
  std::filesystem::file_time_type mtime{};  // recorded/reported,
                                      // never authoritative (the
                                      // file clock epoch is
                                      // unspecified; no ns count)
  std::uint64_t version = 0;          // active version after poll
  std::size_t unrestored_entities = 0;  // see header: destroyed by
                                        // a failed candidate
  bool reloaded() const { return outcome == ReloadOutcome::Reloaded; }
};

// FNV-1a 64 over the raw source bytes. Change detection only.
inline std::uint64_t aicl_content_hash(const std::string& source) {
  std::uint64_t h = 14695981039346656037ull;
  for (unsigned char c : source) {
    h ^= c;
    h *= 1099511628211ull;
  }
  return h;
}

struct HotReloadConfig {
  EntityStatePolicy policy = EntityStatePolicy::PreserveEntities;
  AiPolicy ai_policy{};      // default offline, intensity HIGH
  SandboxLimits limits{};
};

class AiclHotReloader {
 public:
  // Injectable for tests; default is the real vendored-runtime
  // bridge (make_aicl_interpreter). Called once per reload
  // attempt; the returned instance becomes active on success.
  using InterpreterFactory =
      std::function<std::unique_ptr<IAiclInterpreter>(
          const std::string& script_dir)>;

  explicit AiclHotReloader(std::string script_path,
                           HotReloadConfig config = {},
                           InterpreterFactory factory = nullptr)
      : script_path_(std::move(script_path)),
        config_(config),
        factory_(std::move(factory)),
        world_(std::make_unique<ecs::World>()),
        host_(std::make_unique<HostBindings>(*world_, config_.ai_policy,
                                             config_.limits)) {
    const std::string parent =
        std::filesystem::path(script_path_).parent_path().string();
    script_dir_ = parent.empty() ? "." : parent;
  }

  AiclHotReloader(const AiclHotReloader&) = delete;
  AiclHotReloader& operator=(const AiclHotReloader&) = delete;

  // Check the file once; reload if the content hash changed.
  ReloadResult poll() {
    namespace fs = std::filesystem;
    ReloadResult out;
    out.version = version_;
    std::error_code ec;
    if (!fs::exists(script_path_, ec)) {
      // Recreation retries even if the content matches the last
      // bad attempt; matching the active hash is still NoChange.
      has_last_seen_ = false;
      out.outcome = ReloadOutcome::FileMissing;
      out.message = std::string(reload_outcome_name(out.outcome)) +
                    ": " + script_path_;
      return out;
    }
    std::ifstream in(script_path_, std::ios::binary);
    if (!in) {
      has_last_seen_ = false;
      out.outcome = ReloadOutcome::ReadFailed;
      out.message = std::string(reload_outcome_name(out.outcome)) +
                    ": " + script_path_;
      return out;
    }
    const std::string source((std::istreambuf_iterator<char>(in)),
                             std::istreambuf_iterator<char>());
    const auto wt = fs::last_write_time(script_path_, ec);
    if (!ec) out.mtime = wt;
    out.content_hash = aicl_content_hash(source);
    last_mtime_ = out.mtime;

    if (has_active_ && out.content_hash == active_hash_) {
      out.outcome = ReloadOutcome::NoChange;
      out.message = std::string(reload_outcome_name(out.outcome)) +
                    ": content hash unchanged (touch ignored)";
      return out;
    }
    if (has_last_seen_ && out.content_hash == last_seen_hash_) {
      out.outcome = ReloadOutcome::NoChange;
      out.message = std::string(reload_outcome_name(out.outcome)) +
                    ": unchanged since last reload attempt";
      return out;
    }
    last_seen_hash_ = out.content_hash;
    has_last_seen_ = true;
    return attempt(source, out);
  }

  // Execute the active version again (plain execution; mutations
  // stand). Named denial when nothing has loaded successfully.
  RunResult run_active() {
    if (!has_active_ || !interp_) {
      return {AiclError::InterpreterMissing,
              "AICL_HOT_RELOAD_NO_ACTIVE_SCRIPT"};
    }
    RunResult r = run_script(script_path_, active_source_, *host_,
                             interp_.get());
    harvest_host_log();
    return r;
  }

  bool has_active() const { return has_active_; }
  std::uint64_t version() const { return version_; }
  std::uint64_t active_hash() const { return active_hash_; }
  std::filesystem::file_time_type last_mtime() const {
    return last_mtime_;
  }
  EntityStatePolicy policy() const { return config_.policy; }
  const std::string& script_path() const { return script_path_; }
  const std::string& active_source() const { return active_source_; }

  // Invalidated by a successful reload; do not cache across poll().
  ecs::World& world() { return *world_; }
  HostBindings& host() { return *host_; }

  // ENGINE_LOG lines accumulated across host replacements
  // (successful reloads + run_active; a failed candidate's lines
  // are discarded with its rollback).
  const std::vector<std::string>& log_lines() {
    harvest_host_log();
    return log_;
  }

 private:
  struct SnapshotEntry {
    ecs::Entity entity;
    bool has_transform = false;
    ScriptTransform transform{};
  };

  ReloadResult attempt(const std::string& source, ReloadResult out) {
    std::unique_ptr<IAiclInterpreter> candidate_interp =
        factory_ ? factory_(script_dir_)
                 : make_aicl_interpreter(script_dir_);
    const bool reset = has_active_ &&
                       config_.policy == EntityStatePolicy::ResetEntities;

    std::unique_ptr<ecs::World> candidate_world;
    std::vector<SnapshotEntry> snapshot;
    if (reset) {
      candidate_world = make_seeded_world();
    } else {
      snapshot = take_snapshot();
    }
    ecs::World& target = reset ? *candidate_world : *world_;
    auto candidate_host = std::make_unique<HostBindings>(
        target, config_.ai_policy, config_.limits);

    RunResult r;
    if (!candidate_interp) {
      r = {AiclError::InterpreterMissing,
           aicl_error_name(AiclError::InterpreterMissing)};
    } else {
      r = run_script(script_path_, source, *candidate_host,
                     candidate_interp.get());
    }

    if (r.error != AiclError::None) {
      if (!reset) out.unrestored_entities = restore_snapshot(snapshot);
      out.outcome = has_active_ ? ReloadOutcome::RolledBack
                                : ReloadOutcome::LoadFailed;
      out.error = r.error;
      out.message = std::string(reload_outcome_name(out.outcome)) +
                    ": " +
                    (r.message.empty()
                         ? std::string(aicl_error_name(r.error))
                         : r.message);
      if (out.unrestored_entities > 0) {
        out.message += " (" +
                       std::to_string(out.unrestored_entities) +
                       " destroyed entit" +
                       (out.unrestored_entities == 1 ? "y" : "ies") +
                       " recreated under a new handle; original "
                       "handle is stale)";
      }
      // Candidate interpreter/host/(world) discarded here; the
      // active version, host, and (under Reset) world are intact.
      return out;
    }

    harvest_host_log();
    if (reset) {
      world_ = std::move(candidate_world);
      ++reset_epoch_;
    }
    host_ = std::move(candidate_host);
    host_log_harvested_ = 0;
    interp_ = std::move(candidate_interp);
    harvest_host_log();
    active_source_ = source;
    active_hash_ = out.content_hash;
    has_active_ = true;
    ++version_;
    out.outcome = ReloadOutcome::Reloaded;
    out.version = version_;
    out.message = std::string(reload_outcome_name(out.outcome)) +
                  ": version " + std::to_string(version_) + " " +
                  entity_state_policy_name(config_.policy) +
                  " hash " + std::to_string(out.content_hash);
    return out;
  }

  // Fresh world whose generations cannot alias any handle that
  // was ALIVE in an earlier epoch (see header): cycles = epoch+1
  // over every index the current world has alive pushes those
  // generations past any live handle's. Named limit: a handle
  // already stale before the reset, at a sparse index beyond the
  // alive range with generation 0, could alias again if the new
  // script spawns past that index (the ECS does not expose its
  // high-water index, so that range cannot be seeded).
  std::unique_ptr<ecs::World> make_seeded_world() {
    std::uint32_t width = 1;
    for (ecs::Entity e : world_->query(ecs::QuerySpec{}).entities)
      width = std::max(width, e.index + 1);
    auto fresh = std::make_unique<ecs::World>();
    const std::uint64_t cycles = reset_epoch_ + 1;
    for (std::uint64_t c = 0; c < cycles; ++c) {
      std::vector<ecs::Entity> dummies;
      dummies.reserve(width);
      for (std::uint32_t i = 0; i < width; ++i)
        dummies.push_back(fresh->create());
      for (ecs::Entity e : dummies) fresh->destroy(e);
    }
    return fresh;
  }

  std::vector<SnapshotEntry> take_snapshot() const {
    std::vector<SnapshotEntry> snap;
    for (ecs::Entity e : world_->query(ecs::QuerySpec{}).entities) {
      SnapshotEntry entry;
      entry.entity = e;
      if (const ScriptTransform* t = world_->get<ScriptTransform>(e)) {
        entry.has_transform = true;
        entry.transform = *t;
      }
      snap.push_back(entry);
    }
    return snap;
  }

  // Returns how many snapshot entities had been destroyed by the
  // failed candidate and were recreated under a new handle.
  std::size_t restore_snapshot(const std::vector<SnapshotEntry>& snap) {
    std::unordered_set<std::uint64_t> known;
    for (const auto& entry : snap)
      known.insert(static_cast<std::uint64_t>(
          HostBindings::pack(entry.entity)));
    // Destroy whatever the failed candidate spawned.
    for (ecs::Entity e : world_->query(ecs::QuerySpec{}).entities) {
      if (!known.count(
              static_cast<std::uint64_t>(HostBindings::pack(e))))
        world_->destroy(e);
    }
    std::size_t unrestored = 0;
    for (const auto& entry : snap) {
      if (world_->alive(entry.entity)) {
        if (entry.has_transform) {
          world_->upsert<ScriptTransform>(entry.entity,
                                          entry.transform);
        } else if (world_->has<ScriptTransform>(entry.entity)) {
          world_->remove<ScriptTransform>(entry.entity);
        }
      } else {
        const ecs::Entity recreated = world_->create();
        if (entry.has_transform)
          world_->emplace<ScriptTransform>(recreated,
                                           entry.transform);
        ++unrestored;
      }
    }
    return unrestored;
  }

  void harvest_host_log() {
    const std::vector<std::string>& lines = host_->log_lines();
    for (std::size_t i = host_log_harvested_; i < lines.size(); ++i)
      log_.push_back(lines[i]);
    host_log_harvested_ = lines.size();
  }

  std::string script_path_;
  std::string script_dir_;
  HotReloadConfig config_;
  InterpreterFactory factory_;

  std::unique_ptr<ecs::World> world_;
  std::unique_ptr<HostBindings> host_;
  std::unique_ptr<IAiclInterpreter> interp_;  // active instance

  bool has_active_ = false;
  std::string active_source_;
  std::uint64_t active_hash_ = 0;
  std::uint64_t version_ = 0;
  std::uint64_t reset_epoch_ = 0;

  bool has_last_seen_ = false;
  std::uint64_t last_seen_hash_ = 0;
  std::filesystem::file_time_type last_mtime_{};

  std::vector<std::string> log_;
  std::size_t host_log_harvested_ = 0;
};

}  // namespace wf::aicl_host
