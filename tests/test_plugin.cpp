#include <atomic>
#include <stdexcept>
#include <vector>

#include "catch_amalgamated.hpp"
#include "weftforge/core/plugin.h"

namespace {

wf::PluginManifest make_manifest(const std::string& name, const std::string& version,
                                 std::uint32_t api = wf::kPluginApiVersion) {
  wf::PluginManifest manifest;
  manifest.name = name;
  manifest.version = wf::parse_plugin_version(version).value();
  manifest.api_version = api;
  return manifest;
}

wf::PluginRegistry::InitFn ok_init() {
  return [](wf::PluginContext&) { return wf::ok_status(); };
}

}  // namespace

TEST_CASE("plugin version parse and compare", "[unit]") {
  auto v = wf::parse_plugin_version("1.2.3");
  REQUIRE(v.ok());
  REQUIRE(v.value().major == 1);
  REQUIRE(v.value().minor == 2);
  REQUIRE(v.value().patch == 3);
  REQUIRE(wf::to_string(v.value()) == "1.2.3");
  auto short_v = wf::parse_plugin_version("2.5");
  REQUIRE(short_v.ok());
  REQUIRE(short_v.value().patch == 0);
  REQUIRE_FALSE(wf::parse_plugin_version("x.y").ok());
  REQUIRE_FALSE(wf::parse_plugin_version("").ok());
  REQUIRE(wf::compare_versions(wf::PluginVersion{1, 2, 3}, wf::PluginVersion{1, 2, 0}) > 0);
  REQUIRE(wf::compare_versions(wf::PluginVersion{2, 0, 0}, wf::PluginVersion{1, 9, 9}) > 0);
  REQUIRE(wf::compare_versions(wf::PluginVersion{1, 0, 0}, wf::PluginVersion{1, 0, 0}) == 0);
}

TEST_CASE("plugin manifest parse and errors", "[unit][fault]") {
  auto parsed = wf::parse_plugin_manifest(
      "name = audio_fx\n"
      "version = 1.4.2\n"
      "api_version = 1\n"
      "description = Audio effects\n"
      "depends = core_audio>=1.0.0\n"
      "depends = dsp>=2.1.0\n");
  REQUIRE(parsed.ok());
  REQUIRE(parsed.value().name == "audio_fx");
  REQUIRE(parsed.value().version.minor == 4);
  REQUIRE(parsed.value().dependencies.size() == 2);
  REQUIRE(parsed.value().dependencies[0].name == "core_audio");

  REQUIRE_FALSE(wf::parse_plugin_manifest("name = x\nversion = 1.0.0\n").ok());
  REQUIRE_FALSE(wf::parse_plugin_manifest(
                    "name = x\nversion = 1.0.0\napi_version = 1\ndepends = broken\n")
                    .ok());
  REQUIRE_FALSE(wf::parse_plugin_manifest(
                    "name = x\nversion = 1.0.0\napi_version = 1\nmystery = 1\n")
                    .ok());
}

TEST_CASE("plugin load respects dependencies and lifecycle order", "[unit]") {
  wf::EventBus events;
  wf::Config config;
  wf::PluginRegistry registry;
  std::vector<std::string> init_order;
  std::vector<std::string> shutdown_order;

  auto dependent = make_manifest("gameplay", "1.0.0");
  dependent.dependencies.push_back({"physics", wf::PluginVersion{1, 0, 0}});
  REQUIRE(registry
              .register_plugin(dependent,
                               [&init_order](wf::PluginContext& ctx) {
                                 init_order.push_back(ctx.plugin_name());
                                 return wf::ok_status();
                               },
                               [&shutdown_order]() { shutdown_order.push_back("gameplay"); })
              .ok());
  REQUIRE(registry
              .register_plugin(make_manifest("physics", "1.2.0"),
                               [&init_order](wf::PluginContext& ctx) {
                                 init_order.push_back(ctx.plugin_name());
                                 return wf::ok_status();
                               },
                               [&shutdown_order]() { shutdown_order.push_back("physics"); })
              .ok());

  REQUIRE(registry.load_all(events, config).ok());
  REQUIRE(registry.is_loaded("physics"));
  REQUIRE(registry.is_loaded("gameplay"));
  REQUIRE(init_order == std::vector<std::string>{"physics", "gameplay"});

  registry.unload_all();
  REQUIRE(shutdown_order == std::vector<std::string>{"gameplay", "physics"});
  REQUIRE_FALSE(registry.is_loaded("physics"));
}

TEST_CASE("plugin incompatible api version is rejected", "[unit][fault]") {
  wf::EventBus events;
  wf::Config config;
  wf::PluginRegistry registry;
  REQUIRE(registry.register_plugin(make_manifest("future_plugin", "1.0.0", 99), ok_init(), []() {})
              .ok());
  REQUIRE(registry.register_plugin(make_manifest("good_plugin", "1.0.0"), ok_init(), []() {}).ok());
  REQUIRE(registry.load_all(events, config).ok());
  const auto status = registry.status("future_plugin");
  REQUIRE(status.state == wf::PluginState::Rejected);
  REQUIRE(status.detail.find("incompatible") != std::string::npos);
  REQUIRE(registry.is_loaded("good_plugin"));
}

TEST_CASE("plugin missing and outdated dependencies are rejected", "[unit][fault]") {
  wf::EventBus events;
  wf::Config config;
  wf::PluginRegistry registry;
  auto needs_ghost = make_manifest("needs_ghost", "1.0.0");
  needs_ghost.dependencies.push_back({"ghost", wf::PluginVersion{1, 0, 0}});
  REQUIRE(registry.register_plugin(needs_ghost, ok_init(), []() {}).ok());

  auto needs_new = make_manifest("needs_new", "1.0.0");
  needs_new.dependencies.push_back({"old_lib", wf::PluginVersion{2, 0, 0}});
  REQUIRE(registry.register_plugin(needs_new, ok_init(), []() {}).ok());
  REQUIRE(registry.register_plugin(make_manifest("old_lib", "1.0.0"), ok_init(), []() {}).ok());

  REQUIRE(registry.load_all(events, config).ok());
  REQUIRE(registry.status("needs_ghost").state == wf::PluginState::Rejected);
  REQUIRE(registry.status("needs_new").state == wf::PluginState::Rejected);
  REQUIRE(registry.status("needs_new").detail.find("version") != std::string::npos);
  REQUIRE(registry.is_loaded("old_lib"));
}

TEST_CASE("plugin init failure is isolated from the core", "[unit][fault]") {
  wf::EventBus events;
  wf::Config config;
  wf::PluginRegistry registry;
  REQUIRE(registry
              .register_plugin(make_manifest("exploder", "1.0.0"),
                               [](wf::PluginContext&) -> wf::Status {
                                 throw std::runtime_error("plugin exploded");
                               },
                               []() {})
              .ok());
  auto dependent = make_manifest("dependent", "1.0.0");
  dependent.dependencies.push_back({"exploder", wf::PluginVersion{1, 0, 0}});
  REQUIRE(registry.register_plugin(dependent, ok_init(), []() {}).ok());
  REQUIRE(registry.register_plugin(make_manifest("survivor", "1.0.0"), ok_init(), []() {}).ok());

  REQUIRE(registry.load_all(events, config).ok());
  REQUIRE(registry.status("exploder").state == wf::PluginState::Failed);
  REQUIRE(registry.status("exploder").detail.find("plugin exploded") != std::string::npos);
  REQUIRE(registry.status("dependent").state == wf::PluginState::Rejected);
  REQUIRE(registry.is_loaded("survivor"));
}

TEST_CASE("plugin duplicate registration is rejected", "[unit][fault]") {
  wf::PluginRegistry registry;
  REQUIRE(registry.register_plugin(make_manifest("dup", "1.0.0"), ok_init(), []() {}).ok());
  REQUIRE_FALSE(registry.register_plugin(make_manifest("dup", "2.0.0"), ok_init(), []() {}).ok());
  REQUIRE(registry.plugin_count() == 1);
}
