#include <atomic>
#include <cstdint>
#include <vector>

#include "catch_amalgamated.hpp"
#include "weftforge/weftforge.h"

TEST_CASE("M1 integration: deterministic job workload over tracked memory", "[integration]") {
  wf::AppConfig config;
  config.app_name = "weftforge_m1_integration";
  config.worker_threads = 4;
  wf::Application app(config);
  REQUIRE(app.initialize().ok());

  wf::PoolAllocator pool(4096, 8);
  wf::TrackingAllocator tracking(pool);

  auto run_workload = [&]() -> std::uint64_t {
    auto buffer = tracking.allocate(4096, 16, "rng_buffer");
    REQUIRE(buffer.ok());
    auto* values = static_cast<std::uint32_t*>(buffer.value());
    constexpr std::size_t kCount = 1024;

    auto fill = app.jobs().submit([values](wf::JobContext&) {
      wf::RngStream rng(20261208, 7);
      for (std::size_t i = 0; i < kCount; ++i) {
        values[i] = rng.next_u32();
      }
    });
    REQUIRE(fill.ok());

    std::atomic<std::uint64_t> checksum{0};
    auto reduce = app.jobs().submit(
        [values, &checksum](wf::JobContext&) {
          std::uint64_t sum = 0;
          for (std::size_t i = 0; i < kCount; ++i) {
            sum += values[i];
          }
          checksum.store(sum);
        },
        wf::JobPriority::High, {fill.value()});
    REQUIRE(reduce.ok());
    auto result = app.jobs().wait(reduce.value(), 10.0);
    REQUIRE(result.ok());
    REQUIRE(result.value().succeeded);
    REQUIRE(tracking.deallocate(buffer.value(), 4096, 16).ok());
    return checksum.load();
  };

  wf::ScopedTimer timer(wf::PerfRegistry::instance().histogram("integration.workload"));
  const std::uint64_t first = run_workload();
  const std::uint64_t second = run_workload();
  timer.stop();
  REQUIRE(first == second);  // deterministic across runs
  REQUIRE(first != 0);
  REQUIRE(tracking.leak_report().empty());
  REQUIRE(tracking.reconciles());

  REQUIRE(app.run_ticks(3).ok());
  REQUIRE(app.shutdown().ok());
}

TEST_CASE("M1 integration: plugin reacts to engine events", "[integration]") {
  wf::EventBus events;
  wf::Config config;
  config.set("plugin.greeting", "hello");
  wf::PluginRegistry registry;

  auto manifest = wf::parse_plugin_manifest(
      "name = greeter\nversion = 1.0.0\napi_version = 1\ndescription = test plugin\n");
  REQUIRE(manifest.ok());

  std::atomic<int> received{0};
  REQUIRE(registry
              .register_plugin(manifest.value(),
                               [&received](wf::PluginContext& ctx) {
                                 REQUIRE(ctx.config().get_string("plugin.greeting", "") == "hello");
                                 ctx.events().subscribe(
                                     "world.ready",
                                     [&received](const std::string&, const std::string&) {
                                       received.fetch_add(1);
                                     });
                                 ctx.log_info("greeter initialized");
                                 return wf::ok_status();
                               },
                               []() {})
              .ok());
  REQUIRE(registry.load_all(events, config).ok());
  REQUIRE(registry.is_loaded("greeter"));
  REQUIRE(events.publish("world.ready", "") == 1);
  REQUIRE(received.load() == 1);
  registry.unload_all();
  REQUIRE_FALSE(registry.is_loaded("greeter"));
}

TEST_CASE("M1 integration: guarded failure leaves a diagnostic trail", "[integration][fault]") {
  auto dir = wf::fs::make_temp_directory("wf_m1_diag");
  REQUIRE(dir.ok());
  const std::string report_path = dir.value() + "/diag.txt";
  wf::JobSystem jobs(1);
  jobs.start();
  auto handle = jobs.submit([](wf::JobContext&) { throw std::runtime_error("integration boom"); });
  auto result = jobs.wait(handle.value(), 5.0);
  REQUIRE(result.ok());
  REQUIRE_FALSE(result.value().succeeded);

  auto status = wf::run_guarded("integration", []() { throw std::runtime_error("guarded boom"); },
                                report_path);
  REQUIRE_FALSE(status.ok());
  auto report = wf::fs::read_text_file(report_path);
  REQUIRE(report.ok());
  REQUIRE(report.value().find("guarded boom") != std::string::npos);
  jobs.stop();
}
