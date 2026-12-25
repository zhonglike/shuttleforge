#pragma once

// WEFTFORGE core: crash diagnostics (WF-M1-005).
//
// Two paths:
//  - Signal path (Linux): the handler performs only async-signal-safe
//    operations (write(2) to a pre-opened fd, manual integer formatting,
//    frame-pointer chain walk). It records the signal, thread id, module
//    load base and raw return addresses — NO symbol resolution and NO
//    backtrace() call inside the handler (neither is guaranteed
//    async-signal-safe). Symbolization is post-processing
//    (tools/symbolize_crash.py). The signal is then re-raised with the
//    default handler so the process exit status stays truthful.
//  - Exception path: run_guarded() catches exceptions and writes a rich
//    report (build info, platform, thread id, backtrace, recent log tail).
// Reports never include credentials: log lines matching sensitive markers
// are redacted, and no environment dumps are written. Diagnostics failures
// must never cause secondary crashes.

#include <functional>
#include <string>

#include "weftforge/core/result.h"

namespace wf {

// Installs handlers for SIGSEGV/SIGABRT/SIGFPE/SIGILL (Linux). The report
// file is opened at install time so the handler only writes to a ready fd.
Status install_crash_handler(const std::string& report_path);
void uninstall_crash_handler();
bool crash_handler_installed();

// Runs fn; on exception writes a diagnostic report and returns an error
// carrying the exception message. Never rethrows.
Status run_guarded(const std::string& context, const std::function<void()>& fn,
                   const std::string& report_path);

// Symbolized backtrace for the calling thread (non-signal path).
std::string capture_backtrace(int skip_frames = 0);

// Builds a full diagnostic report body (used by run_guarded and tests).
std::string build_diagnostic_report(const std::string& context, const std::string& detail);

// Redacts lines that look like they carry secrets (password/secret/token/
// api_key/credential markers, case-insensitive).
std::string redact_sensitive(const std::string& text);

// OS thread id of the calling thread (gettid on Linux).
long current_thread_id();

}  // namespace wf
