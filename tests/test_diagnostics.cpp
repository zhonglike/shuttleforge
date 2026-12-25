#include <atomic>
#include <cstdlib>
#include <thread>
#include <vector>
#include <stdexcept>

#include "catch_amalgamated.hpp"
#include "weftforge/core/diagnostics.h"
#include "weftforge/core/filesystem.h"
#include "weftforge/core/log.h"

#if defined(__linux__)
#include <csignal>
#include <sys/types.h>
#include <sys/wait.h>
#ifdef _WIN32
#include <process.h>
#define getpid _getpid
#else
#include <unistd.h>
#endif
#endif

TEST_CASE("redaction hides sensitive lines only", "[unit]") {
  const std::string text =
      "normal startup line\n"
      "user password=hunter2 accepted\n"
      "api_key: abc123\n"
      "Authorization: Bearer xyz-token\n"
      "Cookie: session=deadbeef\n"
      "client_secret: shhh\n"
      "-----BEGIN PRIVATE KEY-----\n"
      "another normal line";
  const std::string redacted = wf::redact_sensitive(text);
  REQUIRE(redacted.find("hunter2") == std::string::npos);
  REQUIRE(redacted.find("abc123") == std::string::npos);
  REQUIRE(redacted.find("xyz-token") == std::string::npos);
  REQUIRE(redacted.find("deadbeef") == std::string::npos);
  REQUIRE(redacted.find("shhh") == std::string::npos);
  REQUIRE(redacted.find("BEGIN PRIVATE") == std::string::npos);
  REQUIRE(redacted.find("normal startup line") != std::string::npos);
  REQUIRE(redacted.find("another normal line") != std::string::npos);
  REQUIRE(redacted.find("[redacted") != std::string::npos);
}

TEST_CASE("diagnostic report redacts context and detail", "[unit]") {
  const std::string report =
      wf::build_diagnostic_report("login token=abc123", "failed with password=hunter2");
  REQUIRE(report.find("abc123") == std::string::npos);
  REQUIRE(report.find("hunter2") == std::string::npos);
  REQUIRE(report.find("[redacted") != std::string::npos);
}

TEST_CASE("backtrace capture returns frames", "[unit]") {
  const std::string trace = wf::capture_backtrace(0);
  REQUIRE_FALSE(trace.empty());
  REQUIRE(trace.find('#') != std::string::npos);
}

TEST_CASE("run guarded captures exception into a redacted report", "[unit][fault]") {
  auto dir = wf::fs::make_temp_directory("wf_diag_test");
  REQUIRE(dir.ok());
  const std::string report_path = dir.value() + "/report.txt";

  auto& logger = wf::Logger::instance();
  logger.set_console_enabled(false);
  WF_LOG_INFO("test", "login attempt password=hunter2");
  logger.set_console_enabled(true);

  auto ok = wf::run_guarded("healthy", []() {}, report_path);
  REQUIRE(ok.ok());

  auto failed = wf::run_guarded(
      "exploding", []() { throw std::runtime_error("kaboom-diagnostic"); }, report_path);
  REQUIRE_FALSE(failed.ok());
  REQUIRE(failed.error().message.find("kaboom-diagnostic") != std::string::npos);

  auto report = wf::fs::read_text_file(report_path);
  REQUIRE(report.ok());
  REQUIRE(report.value().find("WEFTFORGE DIAGNOSTIC REPORT") != std::string::npos);
  REQUIRE(report.value().find("context: exploding") != std::string::npos);
  REQUIRE(report.value().find("kaboom-diagnostic") != std::string::npos);
  REQUIRE(report.value().find("tid:") != std::string::npos);
  REQUIRE(report.value().find("backtrace:") != std::string::npos);
  REQUIRE(report.value().find("hunter2") == std::string::npos);
}

TEST_CASE("crash handler install lifecycle", "[unit]") {
#if defined(__linux__)
  auto dir = wf::fs::make_temp_directory("wf_crash_lifecycle");
  REQUIRE(dir.ok());
  const std::string path = dir.value() + "/crash.txt";
  REQUIRE(wf::install_crash_handler(path).ok());
  REQUIRE(wf::crash_handler_installed());
  auto second = wf::install_crash_handler(path);
  REQUIRE_FALSE(second.ok());
  wf::uninstall_crash_handler();
  REQUIRE_FALSE(wf::crash_handler_installed());
#else
  REQUIRE_FALSE(wf::install_crash_handler("crash.txt").ok());
#endif
}

TEST_CASE("crash handler writes report on SIGSEGV", "[fault]") {
#if defined(__linux__)
  auto dir = wf::fs::make_temp_directory("wf_crash_probe");
  REQUIRE(dir.ok());
  const std::string report_path = dir.value() + "/crash.txt";

  const pid_t pid = ::fork();
  REQUIRE(pid >= 0);
  if (pid == 0) {
    // Child: install the handler and crash for real.
    if (!wf::install_crash_handler(report_path).ok()) {
      ::_exit(97);
    }
    volatile int* bad = nullptr;
    *bad = 42;
    ::_exit(99);  // unreachable when the handler works
  }
  int status = 0;
  REQUIRE(::waitpid(pid, &status, 0) == pid);
  REQUIRE(WIFSIGNALED(status));
  REQUIRE(WTERMSIG(status) == SIGSEGV);

  auto report = wf::fs::read_text_file(report_path);
  REQUIRE(report.ok());
  REQUIRE(report.value().find("WEFTFORGE CRASH REPORT") != std::string::npos);
  REQUIRE(report.value().find("signal=SIGSEGV") != std::string::npos);
  REQUIRE(report.value().find("tid=") != std::string::npos);
  // Signal path records raw addresses only (no symbol resolution in handler).
  REQUIRE(report.value().find("base=0x") != std::string::npos);
  REQUIRE(report.value().find("end=0x") != std::string::npos);
  REQUIRE(report.value().find("frame 0x") != std::string::npos);
  REQUIRE(report.value().find("end_of_report") != std::string::npos);
  // Atomic publication: the temp file was renamed over the final path.
  REQUIRE_FALSE(wf::fs::file_exists(report_path + ".tmp"));

  // Post-processing symbolization resolves at least one frame.
  const std::string out_path = report_path + ".symbols";
  const std::string command = "python3 " + std::string(WF_SOURCE_DIR) +
                              "/tools/symbolize_crash.py " + report_path + " " +
                              std::string(WF_TEST_BINARY) + " > " + out_path + " 2>&1";
  const int rc = std::system(command.c_str());
  REQUIRE(rc == 0);
  auto symbols = wf::fs::read_text_file(out_path);
  REQUIRE(symbols.ok());
  REQUIRE(symbols.value().find("SYMBOLIZED resolved=") != std::string::npos);
  REQUIRE(symbols.value().find("resolved=0") == std::string::npos);
#endif
}

TEST_CASE("multi-thread crash produces exactly one complete report", "[fault]") {
#if defined(__linux__)
  auto dir = wf::fs::make_temp_directory("wf_crash_mt");
  REQUIRE(dir.ok());
  const std::string report_path = dir.value() + "/crash.txt";

  const pid_t pid = ::fork();
  REQUIRE(pid >= 0);
  if (pid == 0) {
    if (!wf::install_crash_handler(report_path).ok()) {
      ::_exit(97);
    }
    // Four threads fault at (nearly) the same time; the handler's atomic
    // claim must let exactly one of them write the report (review D-9).
    std::atomic<bool> go{false};
    std::vector<std::thread> threads;
    for (int i = 0; i < 4; ++i) {
      threads.emplace_back([&go]() {
        while (!go.load()) {
          std::this_thread::yield();
        }
        volatile int* bad = nullptr;
        *bad = 42;
      });
    }
    go.store(true);
    for (auto& thread : threads) {
      thread.join();
    }
    ::_exit(99);
  }
  int status = 0;
  REQUIRE(::waitpid(pid, &status, 0) == pid);
  REQUIRE(WIFSIGNALED(status));
  REQUIRE(WTERMSIG(status) == SIGSEGV);

  auto report = wf::fs::read_text_file(report_path);
  REQUIRE(report.ok());
  const std::string& text = report.value();
  const std::string header = "WEFTFORGE CRASH REPORT";
  REQUIRE(text.find(header) != std::string::npos);
  REQUIRE(text.find(header, text.find(header) + header.size()) == std::string::npos);
  REQUIRE(text.find("end_of_report") != std::string::npos);
  REQUIRE(text.find("frame 0x") != std::string::npos);
#endif
}

TEST_CASE("symbolizer fails cleanly on garbage and out-of-module frames", "[fault]") {
#if defined(__linux__)
  auto dir = wf::fs::make_temp_directory("wf_symbolizer");
  REQUIRE(dir.ok());
  const std::string garbage_path = dir.value() + "/garbage.txt";
  REQUIRE(wf::fs::write_text_file_atomic(garbage_path, "not a crash report\n").ok());
  const std::string garbage_out = garbage_path + ".out";
  const std::string garbage_cmd = "python3 " + std::string(WF_SOURCE_DIR) +
                                  "/tools/symbolize_crash.py " + garbage_path + " " +
                                  std::string(WF_TEST_BINARY) + " > " + garbage_out + " 2>&1";
  REQUIRE(std::system(garbage_cmd.c_str()) != 0);
  auto garbage_text = wf::fs::read_text_file(garbage_out);
  REQUIRE(garbage_text.ok());
  REQUIRE(garbage_text.value().find("Traceback") == std::string::npos);
  REQUIRE(garbage_text.value().find("no frames") != std::string::npos);

  // Frames outside [base, end) are marked unresolved, never fabricated.
  const std::string outside_path = dir.value() + "/outside.txt";
  REQUIRE(wf::fs::write_text_file_atomic(outside_path,
                                         "WEFTFORGE CRASH REPORT\nsignal=SIGSEGV\ntid=1\n"
                                         "base=0x1000000\nend=0x2000000\nframe 0x7f0000000000\n"
                                         "end_of_report\n")
              .ok());
  const std::string outside_out = outside_path + ".out";
  const std::string outside_cmd = "python3 " + std::string(WF_SOURCE_DIR) +
                                  "/tools/symbolize_crash.py " + outside_path + " " +
                                  std::string(WF_TEST_BINARY) + " > " + outside_out + " 2>&1";
  REQUIRE(std::system(outside_cmd.c_str()) != 0);  // nothing resolved
  auto outside_text = wf::fs::read_text_file(outside_out);
  REQUIRE(outside_text.ok());
  REQUIRE(outside_text.value().find("unresolved (outside module)") != std::string::npos);
  REQUIRE(outside_text.value().find("complete=yes") != std::string::npos);
#endif
}
