#include <atomic>
#include <string>
#include <vector>

#include "catch_amalgamated.hpp"
#include "weftforge/core/lifecycle.h"
#include "weftforge/core/module_registry.h"

TEST_CASE("module registry initializes in dependency order", "[unit]") {
  wf::ModuleRegistry registry;
  std::vector<std::string> order;
  auto recorder = [&order](const char* name) {
    return [&order, name]() {
      order.emplace_back(name);
      return wf::ok_status();
    };
  };
  REQUIRE(registry.register_module({"game", "1.0", {"physics", "audio"}, recorder("game"), []() {}}).ok());
  REQUIRE(registry.register_module({"physics", "1.0", {"core"}, recorder("physics"), []() {}}).ok());
  REQUIRE(registry.register_module({"audio", "1.0", {"core"}, recorder("audio"), []() {}}).ok());
  REQUIRE(registry.register_module({"core", "1.0", {}, recorder("core"), []() {}}).ok());
  REQUIRE(registry.initialize_all().ok());
  REQUIRE(order.size() == 4);
  REQUIRE(order[0] == "core");
  REQUIRE(order[3] == "game");
  REQUIRE(registry.is_initialized("physics"));
  registry.shutdown_all();
  REQUIRE_FALSE(registry.is_initialized("core"));
}

TEST_CASE("module registry missing dependency fails", "[unit][fault]") {
  wf::ModuleRegistry registry;
  REQUIRE(registry
              .register_module({"lonely", "1.0", {"ghost"}, []() { return wf::ok_status(); }, []() {}})
              .ok());
  auto status = registry.initialize_all();
  REQUIRE_FALSE(status.ok());
  REQUIRE(status.error().code == wf::ErrorCode::DependencyMissing);
}

TEST_CASE("module registry rolls back on init failure", "[unit][fault]") {
  wf::ModuleRegistry registry;
  std::atomic<bool> first_shutdown{false};
  REQUIRE(registry
              .register_module({"first", "1.0", {}, []() { return wf::ok_status(); },
                                [&first_shutdown]() { first_shutdown.store(true); }})
              .ok());
  REQUIRE(registry
              .register_module({"second", "1.0", {"first"},
                                []() {
                                  return wf::make_error(wf::ErrorCode::Internal, "boom");
                                },
                                []() {}})
              .ok());
  auto status = registry.initialize_all();
  REQUIRE_FALSE(status.ok());
  REQUIRE(first_shutdown.load());
  REQUIRE_FALSE(registry.is_initialized("first"));
}

TEST_CASE("module registry rejects duplicates and cycles", "[unit][fault]") {
  wf::ModuleRegistry registry;
  REQUIRE(registry.register_module({"dup", "1.0", {}, nullptr, nullptr}).ok());
  REQUIRE_FALSE(registry.register_module({"dup", "2.0", {}, nullptr, nullptr}).ok());

  wf::ModuleRegistry cyclic;
  REQUIRE(cyclic.register_module({"a", "1.0", {"b"}, nullptr, nullptr}).ok());
  REQUIRE(cyclic.register_module({"b", "1.0", {"a"}, nullptr, nullptr}).ok());
  REQUIRE_FALSE(cyclic.initialize_all().ok());
}

TEST_CASE("application lifecycle end to end", "[integration]") {
  wf::AppConfig config;
  config.app_name = "weftforge_test_app";
  config.worker_threads = 2;
  wf::Application app(config);

  std::atomic<int> ticks_seen{0};
  app.events().subscribe("app.tick", [&ticks_seen](const std::string&, const std::string&) {
    ticks_seen.fetch_add(1);
  });

  REQUIRE_FALSE(app.run_ticks(1).ok());
  REQUIRE(app.initialize().ok());
  REQUIRE(app.initialized());
  REQUIRE_FALSE(app.platform().os_name.empty());
  REQUIRE(app.jobs().running());
  REQUIRE(app.run_ticks(5).ok());
  REQUIRE(app.tick_count() == 5);
  REQUIRE(ticks_seen.load() == 5);
  REQUIRE(app.shutdown().ok());
  REQUIRE_FALSE(app.initialized());
  REQUIRE(app.shutdown().ok());
}
