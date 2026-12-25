// AICL A2 hot-reload tests (2026-12-25): content-hash change
// detection (touch ignored, same-mtime edit caught), candidate
// interpreter/host replacement, PreserveEntities continuity,
// ResetEntities named-stale handles, and syntax/semantic/runtime
// bad-script rollback to the previous version. Real .aicl scripts
// run through the vendored AICL runtime (third_party/aicl +
// src/framework/aicl_runtime.cpp); one case uses a fake
// interpreter to count factory instances. Built only with
// WF_ENABLE_AICL=ON (parent registers in CMake).
#include "catch_amalgamated.hpp"

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>

#include "weftforge/framework/aicl_hot_reload.h"

using namespace wf::aicl_host;
namespace fs = std::filesystem;

namespace {

struct TempDir {
  fs::path path;
  TempDir() {
    static std::atomic<int> counter{0};
    path = fs::temp_directory_path() /
           ("wf_aicl_hot_" +
            std::to_string(std::chrono::steady_clock::now()
                               .time_since_epoch()
                               .count()) +
            "_" + std::to_string(counter.fetch_add(1)));
    fs::create_directories(path);
  }
  ~TempDir() {
    std::error_code ec;
    fs::remove_all(path, ec);
  }
};

void write_file(const fs::path& p, const std::string& content) {
  std::ofstream out(p, std::ios::binary | std::ios::trunc);
  REQUIRE(out.good());
  out << content;
  out.close();
  REQUIRE(out.good());
}

std::int64_t spawn_handle(AiclHotReloader& r) {
  auto [v, e] = r.host().call("ENTITY_SPAWN", {});
  REQUIRE(e == AiclError::None);
  return v.i;
}

double pos(AiclHotReloader& r, std::int64_t handle, const char* axis) {
  auto [v, e] = r.host().call(
      "TRANSFORM_GET", {Value::integer(handle), Value::text(axis)});
  REQUIRE(e == AiclError::None);
  return v.as_double();
}

// Script that moves the pre-spawned entity `handle` by `delta`
// along one axis, reading the other axes back (position continuity
// is observable, not reset to origin).
std::string move_script(std::int64_t handle, const char* axis,
                        const char* delta, const char* logmsg) {
  auto get = [&](const char* a) {
    return std::string("TRANSFORM_GET(e, \"") + a + "\")";
  };
  auto component = [&](const char* a) {
    return std::string(axis) == a ? get(a) + " + (" + delta + ")"
                                  : get(a);
  };
  return "LET e = " + std::to_string(handle) + "\n" +
         "TRANSFORM_SET(e, " + component("x") + ", " +
         component("y") + ", " + component("z") + ")\n" +
         "ENGINE_LOG(\"" + logmsg + "\")\n";
}

struct FakeInterpreter final : IAiclInterpreter {
  RunResult run(const std::string&, const std::string& source,
                HostBindings&) override {
    if (source.find("BAD") != std::string::npos)
      return {AiclError::ScriptError, "E_FAKE bad script"};
    return {AiclError::None, "ok"};
  }
};

}  // namespace

TEST_CASE("aicl hot reload change detection hash over mtime",
          "[aicl][hot_reload]") {
  TempDir dir;
  const fs::path script = dir.path / "main.aicl";
  int factory_calls = 0;
  AiclHotReloader r(script.string(), HotReloadConfig{},
                    [&factory_calls](const std::string&) {
                      ++factory_calls;
                      return std::make_unique<FakeInterpreter>();
                    });
  // Default policy is the named preserve policy.
  REQUIRE(r.policy() == EntityStatePolicy::PreserveEntities);
  REQUIRE(std::string(entity_state_policy_name(r.policy())) ==
          "AICL_HOT_RELOAD_PRESERVE_ENTITIES");
  REQUIRE(aicl_content_hash("a") == aicl_content_hash("a"));
  REQUIRE(aicl_content_hash("a") != aicl_content_hash("b"));

  write_file(script, "LET a = 1\n");
  ReloadResult res = r.poll();
  REQUIRE(res.outcome == ReloadOutcome::Reloaded);
  REQUIRE(res.version == 1);
  REQUIRE(factory_calls == 1);
  REQUIRE(res.content_hash == aicl_content_hash("LET a = 1\n"));

  // Touch: mtime moves, content identical -> no reload, no new
  // interpreter instance.
  const auto wt = fs::last_write_time(script);
  fs::last_write_time(script, wt + std::chrono::seconds(10));
  res = r.poll();
  REQUIRE(res.outcome == ReloadOutcome::NoChange);
  REQUIRE(res.mtime == wt + std::chrono::seconds(10));
  REQUIRE(r.version() == 1);
  REQUIRE(factory_calls == 1);

  // Content change with mtime forced back to the previous value:
  // hash is authoritative, reload still happens.
  const auto wt2 = fs::last_write_time(script);
  write_file(script, "LET a = 2\n");
  fs::last_write_time(script, wt2);
  res = r.poll();
  REQUIRE(res.outcome == ReloadOutcome::Reloaded);
  REQUIRE(res.version == 2);
  REQUIRE(factory_calls == 2);  // new interpreter instance
  REQUIRE(res.mtime == wt2);  // mtime unchanged, hash caught it

  // Bad content: rollback named, version pinned, unchanged bad
  // file does not retry on the next poll.
  write_file(script, "BAD\n");
  res = r.poll();
  REQUIRE(res.outcome == ReloadOutcome::RolledBack);
  REQUIRE(res.error == AiclError::ScriptError);
  REQUIRE(res.message.find("AICL_HOT_RELOAD_ROLLED_BACK") !=
          std::string::npos);
  REQUIRE(res.message.find("E_FAKE") != std::string::npos);
  REQUIRE(r.version() == 2);
  REQUIRE(factory_calls == 3);
  res = r.poll();
  REQUIRE(res.outcome == ReloadOutcome::NoChange);
  REQUIRE(factory_calls == 3);

  // Fixed file reloads again.
  write_file(script, "LET a = 3\n");
  res = r.poll();
  REQUIRE(res.outcome == ReloadOutcome::Reloaded);
  REQUIRE(res.version == 3);
  REQUIRE(factory_calls == 4);

  // Missing file: named, active version kept and still runnable;
  // recreating identical content is NoChange.
  fs::remove(script);
  res = r.poll();
  REQUIRE(res.outcome == ReloadOutcome::FileMissing);
  REQUIRE(res.message.find("AICL_HOT_RELOAD_FILE_MISSING") !=
          std::string::npos);
  REQUIRE(r.has_active());
  REQUIRE(r.run_active().error == AiclError::None);
  write_file(script, "LET a = 3\n");
  REQUIRE(r.poll().outcome == ReloadOutcome::NoChange);
}

TEST_CASE("aicl hot reload preserve entities end-to-end",
          "[aicl][hot_reload]") {
  TempDir dir;
  const fs::path script = dir.path / "main.aicl";
  AiclHotReloader r(script.string());  // real vendored runtime
  const std::int64_t e = spawn_handle(r);

  // v1 moves +x.
  write_file(script, move_script(e, "x", "1.0", "v1 +x"));
  ReloadResult res = r.poll();
  REQUIRE(res.outcome == ReloadOutcome::Reloaded);
  REQUIRE(pos(r, e, "x") == 1.0);
  REQUIRE(r.run_active().error == AiclError::None);
  REQUIRE(pos(r, e, "x") == 2.0);

  // v2 moves +z instead; same mtime forced, hash catches it.
  // Position is continuous (x stays 2) and the old handle is
  // still valid for transform after reload.
  const auto wt = fs::last_write_time(script);
  write_file(script, move_script(e, "z", "1.0", "v2 +z"));
  fs::last_write_time(script, wt);
  res = r.poll();
  REQUIRE(res.outcome == ReloadOutcome::Reloaded);
  REQUIRE(pos(r, e, "x") == 2.0);
  REQUIRE(pos(r, e, "z") == 1.0);
  auto [set_v, set_e] = r.host().call(
      "TRANSFORM_SET", {Value::integer(e), Value::real(2.0),
                        Value::real(5.0), Value::real(1.0)});
  REQUIRE(set_e == AiclError::None);
  REQUIRE(pos(r, e, "y") == 5.0);

  // Touch v2: no reload, no extra movement.
  fs::last_write_time(script,
                      fs::last_write_time(script) +
                          std::chrono::seconds(10));
  REQUIRE(r.poll().outcome == ReloadOutcome::NoChange);
  REQUIRE(pos(r, e, "z") == 1.0);

  // Bad v3 (syntax): rollback, v2 behavior still executable.
  write_file(script, "LET = 3\n");
  res = r.poll();
  REQUIRE(res.outcome == ReloadOutcome::RolledBack);
  REQUIRE(res.error == AiclError::ScriptError);
  REQUIRE(res.message.find("AICL_HOT_RELOAD_ROLLED_BACK") !=
          std::string::npos);
  REQUIRE(r.run_active().error == AiclError::None);
  REQUIRE(pos(r, e, "z") == 2.0);
  REQUIRE(pos(r, e, "x") == 2.0);

  // Fixed v4 moves -x: reloads, continuity kept.
  write_file(script, move_script(e, "x", "-1.0", "v4 -x"));
  res = r.poll();
  REQUIRE(res.outcome == ReloadOutcome::Reloaded);
  REQUIRE(pos(r, e, "x") == 1.0);
  REQUIRE(pos(r, e, "z") == 2.0);
  REQUIRE(pos(r, e, "y") == 5.0);

  // Log accumulated across host-binding replacements.
  REQUIRE(r.log_lines().size() == 5);
  REQUIRE(r.log_lines().front() == "v1 +x");
  REQUIRE(r.log_lines().back() == "v4 -x");
}

TEST_CASE("aicl hot reload bad scripts roll back",
          "[aicl][hot_reload]") {
  TempDir dir;
  const fs::path script = dir.path / "main.aicl";
  AiclHotReloader r(script.string());
  const std::int64_t e = spawn_handle(r);
  write_file(script, move_script(e, "x", "1.0", "v1 +x"));
  REQUIRE(r.poll().outcome == ReloadOutcome::Reloaded);
  REQUIRE(pos(r, e, "x") == 1.0);
  const std::uint64_t good_version = r.version();

  // Semantic error (BREAK outside loop -> E_SEMANTIC).
  write_file(script, "BREAK\n");
  ReloadResult res = r.poll();
  REQUIRE(res.outcome == ReloadOutcome::RolledBack);
  REQUIRE(res.message.find("E_SEMANTIC") != std::string::npos);
  REQUIRE(r.version() == good_version);
  REQUIRE(r.run_active().error == AiclError::None);
  REQUIRE(pos(r, e, "x") == 2.0);

  // Runtime error after mutating: transform snapshot restored.
  write_file(script, "LET e = " + std::to_string(e) +
                         "\nTRANSFORM_SET(e, 100.0, 0.0, 0.0)\n"
                         "THROW \"boom\"\n");
  res = r.poll();
  REQUIRE(res.outcome == ReloadOutcome::RolledBack);
  REQUIRE(res.error == AiclError::ScriptError);
  REQUIRE(pos(r, e, "x") == 2.0);  // not 100: rolled back
  REQUIRE(r.run_active().error == AiclError::None);
  REQUIRE(pos(r, e, "x") == 3.0);

  // Runtime error after spawning: spawned entity removed.
  const std::size_t alive_before = r.world().alive_count();
  write_file(script, "LET s = ENTITY_SPAWN()\nTHROW \"boom\"\n");
  res = r.poll();
  REQUIRE(res.outcome == ReloadOutcome::RolledBack);
  REQUIRE(r.world().alive_count() == alive_before);

  // Syntax error, then a fixed file reloads and changes behavior.
  write_file(script, "LET e = \n");
  REQUIRE(r.poll().outcome == ReloadOutcome::RolledBack);
  write_file(script, move_script(e, "z", "2.0", "v2 +z"));
  res = r.poll();
  REQUIRE(res.outcome == ReloadOutcome::Reloaded);
  REQUIRE(pos(r, e, "x") == 3.0);
  REQUIRE(pos(r, e, "z") == 2.0);
}

TEST_CASE("aicl hot reload reset entities stale handle",
          "[aicl][hot_reload]") {
  TempDir dir;
  const fs::path script = dir.path / "main.aicl";
  HotReloadConfig config;
  config.policy = EntityStatePolicy::ResetEntities;
  AiclHotReloader r(script.string(), config);
  REQUIRE(std::string(entity_state_policy_name(r.policy())) ==
          "AICL_HOT_RELOAD_RESET_ENTITIES");
  const std::int64_t old_handle = spawn_handle(r);

  // Initial load adopts the current world (policy applies to
  // reloads replacing an active version).
  write_file(script, move_script(old_handle, "x", "1.0", "v1 +x"));
  REQUIRE(r.poll().outcome == ReloadOutcome::Reloaded);
  REQUIRE(pos(r, old_handle, "x") == 1.0);

  // v2 spawns its own entity in the fresh world; the old handle
  // is named-stale afterwards (no generation-0 aliasing).
  write_file(script,
             "LET e = ENTITY_SPAWN()\n"
             "TRANSFORM_SET(e, 7.0, 0.0, 0.0)\n"
             "ENGINE_LOG(\"v2 spawn\")\n");
  ReloadResult res = r.poll();
  REQUIRE(res.outcome == ReloadOutcome::Reloaded);
  REQUIRE(r.world().alive_count() == 1);
  auto [alive_v, alive_e] = r.host().call(
      "ENTITY_ALIVE", {Value::integer(old_handle)});
  REQUIRE(alive_e == AiclError::None);
  REQUIRE_FALSE(alive_v.b);
  auto [get_v, get_e] = r.host().call(
      "TRANSFORM_GET",
      {Value::integer(old_handle), Value::text("x")});
  REQUIRE(get_e == AiclError::StaleEntity);
  REQUIRE(std::string(aicl_error_name(get_e)) ==
          "AICL_STALE_ENTITY");
  const auto entities =
      r.world().query(wf::ecs::QuerySpec{}).entities;
  REQUIRE(entities.size() == 1);
  REQUIRE(HostBindings::pack(entities[0]) != old_handle);
  REQUIRE(r.world().get<ScriptTransform>(entities[0])->x == 7.0);

  // Bad v3 under Reset: old world untouched, v2 still executable.
  write_file(script, "LET = 3\n");
  res = r.poll();
  REQUIRE(res.outcome == ReloadOutcome::RolledBack);
  REQUIRE(r.world().alive_count() == 1);
  REQUIRE(r.run_active().error == AiclError::None);
  REQUIRE(r.world().alive_count() == 2);  // v2 spawned again

  // Second reset epoch: handles from the previous epoch are
  // stale too (epoch generation seeding).
  const auto prev_entities =
      r.world().query(wf::ecs::QuerySpec{}).entities;
  REQUIRE(prev_entities.size() == 2);
  write_file(script,
             "LET e = ENTITY_SPAWN()\n"
             "TRANSFORM_SET(e, 9.0, 0.0, 0.0)\n"
             "ENGINE_LOG(\"v4 spawn\")\n");
  REQUIRE(r.poll().outcome == ReloadOutcome::Reloaded);
  REQUIRE(r.world().alive_count() == 1);
  for (wf::ecs::Entity prev : prev_entities) {
    auto [v, err] = r.host().call(
        "TRANSFORM_GET",
        {Value::integer(HostBindings::pack(prev)),
         Value::text("x")});
    REQUIRE(err == AiclError::StaleEntity);
  }
  const auto now = r.world().query(wf::ecs::QuerySpec{}).entities;
  REQUIRE(r.world().get<ScriptTransform>(now[0])->x == 9.0);
}

TEST_CASE("aicl hot reload initial load failure then fix",
          "[aicl][hot_reload]") {
  TempDir dir;
  const fs::path script = dir.path / "main.aicl";
  AiclHotReloader r(script.string());
  write_file(script, "LET = 3\n");
  ReloadResult res = r.poll();
  REQUIRE(res.outcome == ReloadOutcome::LoadFailed);
  REQUIRE(res.message.find("AICL_HOT_RELOAD_LOAD_FAILED") !=
          std::string::npos);
  REQUIRE_FALSE(r.has_active());
  RunResult run = r.run_active();
  REQUIRE(run.error == AiclError::InterpreterMissing);
  REQUIRE(run.message.find("AICL_HOT_RELOAD_NO_ACTIVE_SCRIPT") !=
          std::string::npos);

  write_file(script, "ENGINE_LOG(\"fixed\")\n");
  res = r.poll();
  REQUIRE(res.outcome == ReloadOutcome::Reloaded);
  REQUIRE(r.has_active());
  REQUIRE(r.log_lines().back() == "fixed");
}

TEST_CASE("aicl hot reload destroyed entity rollback limit named",
          "[aicl][hot_reload]") {
  // Documented limit: a failed candidate that DESTROYED an entity
  // cannot resurrect its original generation. The entity is
  // recreated with its snapshot transform under a new handle and
  // the result counts it in unrestored_entities.
  TempDir dir;
  const fs::path script = dir.path / "main.aicl";
  AiclHotReloader r(script.string());
  const std::int64_t e = spawn_handle(r);
  write_file(script, move_script(e, "x", "1.0", "v1 +x"));
  REQUIRE(r.poll().outcome == ReloadOutcome::Reloaded);
  REQUIRE(pos(r, e, "x") == 1.0);

  write_file(script, "ENTITY_DESTROY(" + std::to_string(e) +
                         ")\nTHROW \"boom\"\n");
  ReloadResult res = r.poll();
  REQUIRE(res.outcome == ReloadOutcome::RolledBack);
  REQUIRE(res.unrestored_entities == 1);
  REQUIRE(res.message.find("recreated under a new handle") !=
          std::string::npos);
  REQUIRE(r.world().alive_count() == 1);
  const auto entities =
      r.world().query(wf::ecs::QuerySpec{}).entities;
  REQUIRE(HostBindings::pack(entities[0]) != e);
  REQUIRE(r.world().get<ScriptTransform>(entities[0])->x == 1.0);
  auto [v, err] = r.host().call(
      "TRANSFORM_GET", {Value::integer(e), Value::text("x")});
  REQUIRE(err == AiclError::StaleEntity);
}
