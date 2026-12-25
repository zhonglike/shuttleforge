#include "catch_amalgamated.hpp"
#include "weftforge/core/filesystem.h"
#include "weftforge/core/log.h"
#include "weftforge/core/platform.h"
#include "weftforge/core/result.h"

TEST_CASE("platform detection reports real values", "[unit]") {
  const wf::PlatformInfo info = wf::detect_platform();
  REQUIRE_FALSE(info.os_name.empty());
  REQUIRE(info.os_name != "Unknown");
  REQUIRE_FALSE(info.arch.empty());
  REQUIRE(info.arch != "unknown");
  REQUIRE(info.cpu_cores >= 1);
  REQUIRE_FALSE(info.compiler.empty());
  const std::string summary = wf::platform_summary(info);
  REQUIRE(summary.find(info.os_name) != std::string::npos);
}

TEST_CASE("result ok and error paths", "[unit]") {
  wf::Result<int> good(42);
  REQUIRE(good.ok());
  REQUIRE(good.value() == 42);

  wf::Result<int> bad(wf::make_error(wf::ErrorCode::NotFound, "missing"));
  REQUIRE_FALSE(bad.ok());
  REQUIRE(bad.error().code == wf::ErrorCode::NotFound);
  REQUIRE(std::string(wf::to_string(bad.error().code)) == "NotFound");

  REQUIRE(wf::ok_status().ok());
  wf::Status failed = wf::make_error(wf::ErrorCode::Timeout, "too slow");
  REQUIRE_FALSE(failed.ok());
  REQUIRE(std::string(wf::to_string(wf::ErrorCode::ShutDown)) == "ShutDown");
  REQUIRE(std::string(wf::to_string(wf::ErrorCode::AllocationFailed)) == "AllocationFailed");
}

TEST_CASE("logger writes auditable file lines and keeps recent ring", "[unit]") {
  auto dir = wf::fs::make_temp_directory("wf_log_test");
  REQUIRE(dir.ok());
  const std::string path = dir.value() + "/test.log";

  auto& logger = wf::Logger::instance();
  logger.set_console_enabled(false);
  REQUIRE(logger.add_file_sink(path).ok());
  logger.set_level(wf::LogLevel::Info);
  WF_LOG_DEBUG("test", "this debug line must be filtered out");
  WF_LOG_INFO("test", "hello weftforge");
  logger.flush();
  logger.close_file_sink();
  logger.set_console_enabled(true);

  auto content = wf::fs::read_text_file(path);
  REQUIRE(content.ok());
  REQUIRE(content.value().find("[INFO] [test] hello weftforge") != std::string::npos);
  REQUIRE(content.value().find("filtered out") == std::string::npos);
  REQUIRE(content.value().size() > 4);
  REQUIRE(content.value()[0] == '2');

  const auto recent = logger.recent_lines(5);
  REQUIRE_FALSE(recent.empty());
  REQUIRE(recent.back().find("hello weftforge") != std::string::npos);
}
