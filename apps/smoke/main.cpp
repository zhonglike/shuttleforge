// WEFTFORGE smoke application: the M0 native entry point.
//
// Exercises the foundation end to end on a real run: platform detection,
// config loading, logging, module lifecycle, parallel tasks, generational
// resource handles, binary serialization with CRC, and game-time advance.
// Exits non-zero if any step fails.

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/weftforge.h"

namespace {

struct SmokeArgs {
  int ticks = 10;
  std::string log_file;
  std::string config_file;
};

wf::Result<SmokeArgs> parse_args(int argc, char** argv) {
  SmokeArgs args;
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--ticks" && i + 1 < argc) {
      args.ticks = std::stoi(argv[++i]);
    } else if (arg == "--log" && i + 1 < argc) {
      args.log_file = argv[++i];
    } else if (arg == "--config" && i + 1 < argc) {
      args.config_file = argv[++i];
    } else if (arg == "--help") {
      std::printf("usage: weftforge_smoke [--ticks N] [--log PATH] [--config PATH]\n");
      return wf::make_error(wf::ErrorCode::InvalidArgument, "help requested");
    } else {
      return wf::make_error(wf::ErrorCode::InvalidArgument, "unknown argument: " + arg);
    }
  }
  return args;
}

int fail(const std::string& step, const wf::Error& error) {
  std::fprintf(stderr, "SMOKE_FAIL step=%s code=%s message=%s\n", step.c_str(),
               wf::to_string(error.code), error.message.c_str());
  return 1;
}

}  // namespace

int main(int argc, char** argv) {
  auto args_result = parse_args(argc, argv);
  if (!args_result) {
    return args_result.error().message == "help requested" ? 0 : fail("args", args_result.error());
  }
  const SmokeArgs args = args_result.value();

  wf::AppConfig app_config;
  app_config.app_name = "weftforge_smoke";
  app_config.log_file = args.log_file;
  app_config.config_file = args.config_file;

  wf::Application app(app_config);

  std::atomic<int> tick_events{0};
  app.events().subscribe("app.tick", [&tick_events](const std::string&, const std::string&) {
    tick_events.fetch_add(1);
  });

  bool module_a_ready = false;
  bool module_b_ready = false;
  auto reg_a = app.modules().register_module(
      {"smoke.module_a", "0.1.0", {}, [&module_a_ready]() {
         module_a_ready = true;
         return wf::ok_status();
       },
       [&module_a_ready]() { module_a_ready = false; }});
  if (!reg_a) {
    return fail("register_module_a", reg_a.error());
  }
  auto reg_b = app.modules().register_module(
      {"smoke.module_b", "0.1.0", {"smoke.module_a"},
       [&module_b_ready, &module_a_ready]() -> wf::Status {
         if (!module_a_ready) {
           return wf::make_error(wf::ErrorCode::DependencyMissing, "module_a not ready");
         }
         module_b_ready = true;
         return wf::ok_status();
       },
       [&module_b_ready]() { module_b_ready = false; }});
  if (!reg_b) {
    return fail("register_module_b", reg_b.error());
  }

  if (auto status = app.initialize(); !status) {
    return fail("initialize", status.error());
  }
  if (!module_a_ready || !module_b_ready) {
    return fail("modules", wf::make_error(wf::ErrorCode::Internal, "modules not ready"));
  }

  // Job system check: 4 chunk jobs + a dependent reduce job must sum to 500500.
  std::atomic<std::int64_t> partial[4];
  for (auto& slot : partial) {
    slot.store(0);
  }
  std::vector<wf::JobHandle> chunk_jobs;
  for (int chunk = 0; chunk < 4; ++chunk) {
    auto submitted = app.jobs().submit([chunk, &partial](wf::JobContext&) {
      std::int64_t sum = 0;
      for (std::int64_t n = chunk * 250 + 1; n <= (chunk + 1) * 250; ++n) {
        sum += n;
      }
      partial[chunk].store(sum);
    });
    if (!submitted) {
      return fail("jobs_submit", submitted.error());
    }
    chunk_jobs.push_back(submitted.value());
  }
  std::atomic<std::int64_t> total{0};
  auto reduce = app.jobs().submit(
      [&partial, &total](wf::JobContext&) {
        std::int64_t sum = 0;
        for (auto& slot : partial) {
          sum += slot.load();
        }
        total.store(sum);
      },
      wf::JobPriority::High, chunk_jobs);
  if (!reduce) {
    return fail("jobs_reduce_submit", reduce.error());
  }
  auto reduce_result = app.jobs().wait(reduce.value(), 10.0);
  if (!reduce_result || !reduce_result.value().succeeded) {
    return fail("jobs", wf::make_error(wf::ErrorCode::Internal, "reduce job failed"));
  }
  if (total.load() != 500500) {
    return fail("jobs", wf::make_error(wf::ErrorCode::Internal,
                                       "parallel sum mismatch: " + std::to_string(total.load())));
  }

  // Deterministic RNG check: identical seeds reproduce; known PCG32 vector.
  wf::RngStream rng_a(42, 54);
  wf::RngStream rng_b(42, 54);
  if (rng_a.next_u32() != 0xa15c02b7u) {
    return fail("rng", wf::make_error(wf::ErrorCode::Internal, "PCG32 known-answer mismatch"));
  }
  rng_b.next_u32();
  for (int i = 0; i < 100; ++i) {
    if (rng_a.next_u32() != rng_b.next_u32()) {
      return fail("rng", wf::make_error(wf::ErrorCode::Internal, "RNG reproducibility failure"));
    }
  }

  // Resource handle check: create, read, release, stale-handle rejection.
  wf::HandleAllocator<std::string> resources;
  auto handle = resources.create("smoke-resource");
  if (resources.get(handle) == nullptr || *resources.get(handle) != "smoke-resource") {
    return fail("resources", wf::make_error(wf::ErrorCode::Internal, "resource read failed"));
  }
  if (!resources.release(handle) || resources.get(handle) != nullptr) {
    return fail("resources", wf::make_error(wf::ErrorCode::Internal, "stale handle accepted"));
  }

  // Serialization round-trip with CRC.
  wf::BinaryWriter writer;
  writer.write_header(0x57464F52u, 1u);  // "WFOR"
  writer.write_string("weftforge");
  writer.write_i64(-42);
  writer.write_f64(3.25);
  writer.finalize_with_crc();
  wf::BinaryReader reader(writer.bytes());
  if (auto status = reader.verify_crc(); !status) {
    return fail("serialization_crc", status.error());
  }
  auto magic = reader.read_u32();
  auto version = reader.read_u32();
  auto name = reader.read_string();
  auto number = reader.read_i64();
  auto ratio = reader.read_f64();
  if (!magic || !version || !name || !number || !ratio || magic.value() != 0x57464F52u ||
      version.value() != 1u || name.value() != "weftforge" || number.value() != -42 ||
      ratio.value() != 3.25) {
    return fail("serialization", wf::make_error(wf::ErrorCode::Internal, "round-trip mismatch"));
  }

  {
    wf::ScopedTimer tick_timer(wf::PerfRegistry::instance().histogram("smoke.run_ticks"));
    if (auto status = app.run_ticks(args.ticks); !status) {
      return fail("run_ticks", status.error());
    }
  }
  if (tick_events.load() != args.ticks) {
    return fail("events", wf::make_error(wf::ErrorCode::Internal, "tick event count mismatch"));
  }

  const auto datetime = app.time().world_datetime();
  WF_LOG_INFO("smoke", "world time: " + std::to_string(datetime.year) + "-" +
                           std::to_string(datetime.month) + "-" + std::to_string(datetime.day));

  if (auto status = app.shutdown(); !status) {
    return fail("shutdown", status.error());
  }

  std::printf("WEFTFORGE_SMOKE_OK ticks=%d parallel_sum=%lld platform=\"%s\"\n", args.ticks,
              static_cast<long long>(total.load()),
              wf::platform_summary(app.platform()).c_str());
  std::printf("PERF_JSON %s\n", wf::PerfRegistry::instance().to_json().c_str());
  return 0;
}
