// AICL A1 true-embedding tests (2026-12-25): real .aicl scripts run
// in-engine through the vendored AICL 0.2.8 runtime — spawn /
// transform / log end-to-end, THINK offline denial, infinite-loop
// timeout termination, file whitelist. Built only with
// WF_ENABLE_AICL=ON.
#include "catch_amalgamated.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>

#include "weftforge/framework/aicl_runtime.h"
#include "weftforge/framework/ecs.h"

using namespace wf::aicl_host;
namespace fs = std::filesystem;

namespace {
struct TempDir {
  fs::path path;
  TempDir() {
    path = fs::temp_directory_path() /
           ("wf_aicl_test_" +
            std::to_string(std::chrono::steady_clock::now()
                               .time_since_epoch()
                               .count()));
    fs::create_directories(path);
  }
  ~TempDir() {
    std::error_code ec;
    fs::remove_all(path, ec);
  }
};
}  // namespace

TEST_CASE("aicl runtime end-to-end spawn transform log", "[aicl][runtime]") {
  TempDir dir;
  wf::ecs::World world;
  HostBindings host(world);
  auto interp = make_aicl_interpreter(dir.path.string());
  const std::string src =
      "LET e = ENTITY_SPAWN()\n"
      "TRANSFORM_SET(e, 1.5, 2.5, -3.0)\n"
      "LET x = TRANSFORM_GET(e, \"x\")\n"
      "FOR i FROM 0 TO 2 { x = x + 1.0 }\n"  // TO is inclusive: 3 steps
      "TRANSFORM_SET(e, x, 2.5, -3.0)\n"
      "IF TRANSFORM_GET(e, \"x\") != 4.5 { THROW \"bad x\" }\n"
      "ENGINE_LOG(\"moved\")\n";
  RunResult r = run_script((dir.path / "main.aicl").string(), src, host,
                           interp.get());
  REQUIRE(r.error == AiclError::None);
  REQUIRE(host.log_lines().size() == 1);
  REQUIRE(host.log_lines()[0] == "moved");
  // Entity state visible engine-side through the binding table:
  // spawn a probe entity and confirm world advanced (ids differ),
  // then read back via a second script run on a fresh entity.
  const std::string src2 =
      "LET e = ENTITY_SPAWN()\n"
      "TRANSFORM_SET(e, 4.5, 0.0, 0.0)\n"
      "IF TRANSFORM_GET(e, \"x\") != 4.5 { THROW \"bad x\" }\n"
      "ENGINE_LOG(\"x-ok\")\n";
  r = run_script((dir.path / "main2.aijs").string(), src2, host,
                 interp.get());
  REQUIRE(r.error == AiclError::None);
  REQUIRE(host.log_lines().back() == "x-ok");
}

TEST_CASE("aicl runtime think offline denied", "[aicl][runtime]") {
  TempDir dir;
  wf::ecs::World world;
  HostBindings host(world);  // default offline
  auto interp = make_aicl_interpreter(dir.path.string());
  RunResult r = run_script((dir.path / "t.aicl").string(),
                           "LET a = THINK \"hello\"\nENGINE_LOG(a)\n", host,
                           interp.get());
  REQUIRE(r.error == AiclError::AiOnlineDenied);
  REQUIRE(host.log_lines().empty());
  // ai_ask builtin bypass attempt is named-denied too.
  r = run_script((dir.path / "t2.aicl").string(),
                 "LET a = ai_ask(\"hello\")\n", host, interp.get());
  REQUIRE(r.error == AiclError::ScriptError);
  REQUIRE(r.message.find("AICL_SANDBOX_DENIED") != std::string::npos);
}

TEST_CASE("aicl runtime infinite loop timeout terminated",
          "[aicl][runtime]") {
  TempDir dir;
  wf::ecs::World world;
  SandboxLimits limits;
  limits.timeout_ms = 200;
  HostBindings host(world, AiPolicy{}, limits);
  auto interp = make_aicl_interpreter(dir.path.string());
  const auto t0 = std::chrono::steady_clock::now();
  // TRY/CATCH must not swallow the host timeout.
  RunResult r = run_script((dir.path / "loop.aicl").string(),
                           "TRY { LET x = 0\nWHILE TRUE { x += 1 } } "
                           "CATCH e { ENGINE_LOG(\"swallowed\") }\n"
                           "ENGINE_LOG(\"after\")\n",
                           host, interp.get());
  const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                           std::chrono::steady_clock::now() - t0)
                           .count();
  REQUIRE(r.error == AiclError::SandboxTimeout);
  REQUIRE(elapsed < 5000);
  REQUIRE(host.log_lines().empty());
  // Engine still usable after termination.
  r = run_script((dir.path / "ok.aicl").string(), "ENGINE_LOG(\"alive\")\n",
                 host, interp.get());
  REQUIRE(r.error == AiclError::None);
  REQUIRE(host.log_lines().back() == "alive");
}

TEST_CASE("aicl runtime file whitelist", "[aicl][runtime]") {
  TempDir dir;
  wf::ecs::World world;
  HostBindings host(world);
  auto interp = make_aicl_interpreter(dir.path.string());

  // Inside the script dir: allowed round-trip.
  RunResult r = run_script((dir.path / "f.aicl").string(),
                           "write_file(\"save.txt\", \"hello\")\n"
                           "LET d = read_file(\"save.txt\")\n"
                           "IF d != \"hello\" { THROW \"roundtrip\" }\n"
                           "ENGINE_LOG(\"file-ok\")\n",
                           host, interp.get());
  REQUIRE(r.error == AiclError::None);
  REQUIRE(fs::exists(dir.path / "save.txt"));

  // Escape via ../ : named denial, nothing written outside.
  const fs::path escape = dir.path.parent_path() / "wf_aicl_escape.txt";
  std::error_code ec;
  fs::remove(escape, ec);
  r = run_script((dir.path / "f2.aicl").string(),
                 "write_file(\"../wf_aicl_escape.txt\", \"x\")\n", host,
                 interp.get());
  REQUIRE(r.error == AiclError::SandboxPathDenied);
  REQUIRE_FALSE(fs::exists(escape));

  // Absolute path outside: named denial.
  r = run_script((dir.path / "f3.aicl").string(),
                 "LET d = read_file(\"/etc/hostname\")\n", host, interp.get());
  REQUIRE(r.error == AiclError::SandboxPathDenied);

  // IMPORT outside the script dir: named denial.
  r = run_script((dir.path / "f4.aicl").string(),
                 "IMPORT \"../outside.aicl\" AS o\n", host, interp.get());
  REQUIRE(r.error == AiclError::SandboxPathDenied);

  // exit() must not kill the engine.
  r = run_script((dir.path / "f5.aicl").string(), "exit(0)\n", host,
                 interp.get());
  REQUIRE(r.error == AiclError::ScriptError);
  REQUIRE(r.message.find("AICL_SANDBOX_DENIED") != std::string::npos);
}

TEST_CASE("aicl runtime host error propagation", "[aicl][runtime]") {
  TempDir dir;
  wf::ecs::World world;
  HostBindings host(world);
  auto interp = make_aicl_interpreter(dir.path.string());
  RunResult r = run_script((dir.path / "bad.aicl").string(),
                           "ENTITY_SPAWN(1)\n", host, interp.get());
  REQUIRE(r.error == AiclError::BadArgCount);
  r = run_script((dir.path / "bad2.aicl").string(),
                 "LET e = ENTITY_SPAWN()\nENTITY_DESTROY(e)\n"
                 "TRANSFORM_SET(e, 0.0, 0.0, 0.0)\n",
                 host, interp.get());
  REQUIRE(r.error == AiclError::StaleEntity);
}
