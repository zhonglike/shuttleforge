// AICL host adapter tests (2026-12-25, A0).
// Adapter logic only: in-engine AICL execution NOT_VERIFIED until
// the runtime bridge is registered and built in-tree (see
// docs/design/AICL_SUPPORT_SPEC.md). An out-of-tree bridge run
// against the real AICL sources is recorded there.
#include "catch_amalgamated.hpp"

#include <string>
#include <vector>

#include "weftforge/framework/aicl_host.h"

using namespace wf::aicl_host;

namespace {
// Fake interpreter: proves the boundary contract (bindings are
// callable during a run, errors propagate), not AICL execution.
class FakeInterpreter : public IAiclInterpreter {
 public:
  RunResult run(const std::string&, const std::string&,
                HostBindings& host) override {
    auto spawned = host.call("ENTITY_SPAWN", {});
    if (spawned.second != AiclError::None) return {spawned.second, "spawn"};
    entity = spawned.first.i;
    auto moved = host.call(
        "TRANSFORM_SET",
        {Value::integer(entity), Value::real(1.5), Value::real(2.5),
         Value::real(-3.0)});
    if (moved.second != AiclError::None) return {moved.second, "move"};
    return {AiclError::None, "ok sk-testsecret123456"};
  }
  std::int64_t entity = 0;
};
}  // namespace

TEST_CASE("aicl validate extensions and format", "[aicl]") {
  SandboxLimits limits;
  REQUIRE(validate_script("a.aicl", "PRINT 1", limits) == AiclError::None);
  REQUIRE(validate_script("a.aijs", "PRINT 1", limits) == AiclError::None);
  REQUIRE(validate_script("a.AICL", "PRINT 1", limits) == AiclError::None);
  REQUIRE(validate_script("a.lua", "PRINT 1", limits) ==
          AiclError::BadExtension);
  REQUIRE(validate_script("a.aicl", "", limits) == AiclError::EmptySource);
  REQUIRE(validate_script("a.aicl", std::string("x\0y", 3), limits) ==
          AiclError::BinarySource);
  limits.max_source_bytes = 4;
  REQUIRE(validate_script("a.aicl", "PRINT 12345", limits) ==
          AiclError::SourceTooLarge);
  ScriptInfo info;
  REQUIRE(validate_script("a.aicl", "LET a = ASK \"hi\"", SandboxLimits{},
                          &info) == AiclError::None);
  REQUIRE(info.uses_ai);
  REQUIRE_FALSE(info.sets_api_key);
}

TEST_CASE("aicl ai policy offline default and intensity", "[aicl]") {
  AiPolicy policy;
  REQUIRE_FALSE(policy.online_allowed);
  REQUIRE(policy.intensity == Intensity::High);
  REQUIRE(policy.authorize("THINK") == AiclError::AiOnlineDenied);
  policy.online_allowed = true;
  REQUIRE(policy.authorize("THINK") == AiclError::None);
  REQUIRE(parse_intensity("low") == Intensity::Low);
  REQUIRE(parse_intensity("HIGH") == Intensity::High);
  REQUIRE(parse_intensity("ULTRA") == Intensity::Max);
  REQUIRE_FALSE(parse_intensity("turbo").has_value());
  REQUIRE(redact_secrets("key sk-abcdef123456 end") == "key sk-*** end");
  REQUIRE(redact_secrets("no secret here") == "no secret here");
}

TEST_CASE("aicl host bindings drive ecs world", "[aicl]") {
  wf::ecs::World world;
  HostBindings host(world);
  host.begin_run();
  auto spawned = host.call("ENTITY_SPAWN", {});
  REQUIRE(spawned.second == AiclError::None);
  const std::int64_t e = spawned.first.i;
  REQUIRE(host.call("ENTITY_ALIVE", {Value::integer(e)}).first.b);
  REQUIRE(host.call("TRANSFORM_SET",
                    {Value::integer(e), Value::real(1.5), Value::real(2.5),
                     Value::integer(-3)})
              .second == AiclError::None);
  auto x = host.call("TRANSFORM_GET", {Value::integer(e), Value::text("x")});
  REQUIRE(x.second == AiclError::None);
  REQUIRE(x.first.f == 1.5);
  REQUIRE(host.call("TRANSFORM_GET", {Value::integer(e), Value::text("w")})
              .second == AiclError::BadArgType);
  REQUIRE(host.call("ENTITY_DESTROY", {Value::integer(e)}).second ==
          AiclError::None);
  REQUIRE_FALSE(host.call("ENTITY_ALIVE", {Value::integer(e)}).first.b);
  // Stale handle named-rejected, never silently reused.
  REQUIRE(host.call("TRANSFORM_SET",
                    {Value::integer(e), Value::real(0), Value::real(0),
                     Value::real(0)})
              .second == AiclError::StaleEntity);
  REQUIRE(host.call("NOPE", {}).second == AiclError::UnknownBinding);
  REQUIRE(host.call("ENTITY_SPAWN", {Value::integer(1)}).second ==
          AiclError::BadArgCount);
  REQUIRE(host.call("ENGINE_LOG", {Value::text("hi sk-abcdef123456")})
              .second == AiclError::None);
  REQUIRE(host.log_lines().back() == "hi sk-***");
  // AI binding offline named-denied.
  REQUIRE(host.call("AI_THINK", {Value::text("why")}).second ==
          AiclError::AiOnlineDenied);
  REQUIRE(HostBindings::name_map().at("entity.spawn") == "ENTITY_SPAWN");
  REQUIRE(host.binding_names().size() == 7);
}

TEST_CASE("aicl sandbox limits named-terminate", "[aicl]") {
  wf::ecs::World world;
  SandboxLimits limits;
  limits.max_host_calls = 3;
  HostBindings host(world, AiPolicy{}, limits);
  host.begin_run();
  for (int i = 0; i < 3; ++i)
    REQUIRE(host.call("ENTITY_SPAWN", {}).second == AiclError::None);
  REQUIRE(host.call("ENTITY_SPAWN", {}).second ==
          AiclError::SandboxStepLimit);
  SandboxMeter meter(SandboxLimits{});
  meter.begin();
  REQUIRE(meter.charge_memory(1u << 20) == AiclError::None);
  REQUIRE(meter.charge_memory(64u << 20) ==
          AiclError::SandboxMemoryLimit);
}

TEST_CASE("aicl run_script gating and interpreter boundary", "[aicl]") {
  wf::ecs::World world;
  HostBindings host(world);
  // No interpreter linked: named-deny, never fake-run.
  auto r = run_script("game.aicl", "PRINT 1", host, nullptr);
  REQUIRE(r.error == AiclError::InterpreterMissing);
  // AI script offline: denied before interpreter is even consulted.
  FakeInterpreter fake;
  r = run_script("game.aicl", "LET a = THINK \"plan\"", host, &fake);
  REQUIRE(r.error == AiclError::AiOnlineDenied);
  // Plain script through the boundary: entity spawned and moved.
  r = run_script("game.aijs", "PRINT 1", host, &fake);
  REQUIRE(r.error == AiclError::None);
  REQUIRE(r.message.find("sk-testsecret") == std::string::npos);
  auto y = host.call("TRANSFORM_GET",
                     {Value::integer(fake.entity), Value::text("y")});
  REQUIRE(y.first.f == 2.5);
  REQUIRE(world.alive_count() == 1);
}
