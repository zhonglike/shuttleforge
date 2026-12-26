#include "weftforge/core/diagnostics.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <exception>
#include <sstream>

#include "weftforge/build_info.h"
#include "weftforge/core/filesystem.h"
#include "weftforge/core/log.h"
#include "weftforge/core/platform.h"

#if defined(__linux__)
#include <csignal>
#include <dlfcn.h>
#include <execinfo.h>
#include <fcntl.h>
#include <sys/syscall.h>
#include <unistd.h>
#endif
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dbghelp.h>
#pragma comment(lib, "dbghelp.lib")
#endif

namespace wf {

long current_thread_id() {
#if defined(__linux__)
  return static_cast<long>(::syscall(SYS_gettid));
#else
  return 0;
#endif
}

std::string redact_sensitive(const std::string& text) {
  static const char* kMarkers[] = {"password",     "passwd",       "secret",    "token",
                                   "api_key",      "apikey",       "credential", "private_key",
                                   "authorization", "bearer",      "cookie",    "session",
                                   "access_key",   "secret_key",   "client_secret",
                                   "refresh_token", "-----begin"};
  std::istringstream input(text);
  std::ostringstream out;
  std::string line;
  bool first = true;
  while (std::getline(input, line)) {
    std::string lowered = line;
    std::transform(lowered.begin(), lowered.end(), lowered.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    bool sensitive = false;
    for (const char* marker : kMarkers) {
      if (lowered.find(marker) != std::string::npos) {
        sensitive = true;
        break;
      }
    }
    if (!first) {
      out << '\n';
    }
    first = false;
    out << (sensitive ? "[redacted sensitive line]" : line);
  }
  return out.str();
}

std::string capture_backtrace(int skip_frames) {
#if defined(__linux__)
  void* frames[64];
  const int count = ::backtrace(frames, 64);
  if (count <= 0) {
    return "(backtrace unavailable)";
  }
  char** symbols = ::backtrace_symbols(frames, count);
  std::ostringstream out;
  for (int i = skip_frames; i < count; ++i) {
    out << "  #" << i << ' ' << (symbols != nullptr ? symbols[i] : "(unknown)") << '\n';
  }
  if (symbols != nullptr) {
    std::free(symbols);
  }
  return out.str();
#elif defined(_WIN32)
  void* frames[64];
  const USHORT count = CaptureStackBackTrace(0, 64, frames, nullptr);
  if (count == 0) {
    return "(backtrace unavailable)";
  }
  static const bool sym_ready = [] {
    SymSetOptions(SYMOPT_LOAD_LINES | SYMOPT_UNDNAME);
    return SymInitialize(GetCurrentProcess(), nullptr, TRUE) != FALSE;
  }();
  std::ostringstream out;
  alignas(SYMBOL_INFO) char symbol_storage[sizeof(SYMBOL_INFO) + 512];
  for (USHORT i = 0; i < count; ++i) {
    if (static_cast<int>(i) < skip_frames) continue;
    out << "  #" << i << ' ';
    bool named = false;
    if (sym_ready) {
      auto* symbol = reinterpret_cast<SYMBOL_INFO*>(symbol_storage);
      symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
      symbol->MaxNameLen = 512;
      DWORD64 displacement = 0;
      if (SymFromAddr(GetCurrentProcess(), reinterpret_cast<DWORD64>(frames[i]),
                      &displacement, symbol) != FALSE) {
        out << symbol->Name << "+0x" << std::hex << displacement << std::dec;
        named = true;
      }
    }
    if (!named) {
      out << "(unknown)";
    }
    out << " [0x" << std::hex << reinterpret_cast<std::uintptr_t>(frames[i]) << std::dec << "]\n";
  }
  return out.str();
#else
  (void)skip_frames;
  return "(backtrace unsupported on this platform)";
#endif
}

std::string build_diagnostic_report(const std::string& context, const std::string& detail) {
  std::ostringstream out;
  out << "WEFTFORGE DIAGNOSTIC REPORT\n";
  out << "time_utc: " << format_timestamp_utc() << '\n';
  out << "context: " << redact_sensitive(context) << '\n';
  out << "detail: " << redact_sensitive(detail) << '\n';
  out << "tid: " << current_thread_id() << '\n';
  out << "build: " << build_info::kVersion << " (" << build_info::kGitRevision << ") "
      << build_info::kBuildType << '\n';
  out << "platform: " << platform_summary(detect_platform()) << '\n';
  out << "backtrace:\n" << capture_backtrace(2);
  out << "recent_log:\n";
  for (const std::string& line : Logger::instance().recent_lines(20)) {
    out << "  " << redact_sensitive(line) << '\n';
  }
  return out.str();
}

Status run_guarded(const std::string& context, const std::function<void()>& fn,
                   const std::string& report_path) {
  try {
    fn();
    return ok_status();
  } catch (const std::exception& ex) {
    const std::string report = build_diagnostic_report(context, ex.what());
    if (!report_path.empty()) {
      (void)fs::write_text_file_atomic(report_path, report);
    }
    WF_LOG_ERROR("diagnostics", "guarded failure in " + context + ": " + ex.what());
    return make_error(ErrorCode::Internal, std::string("exception in ") + context + ": " + ex.what());
  } catch (...) {
    const std::string report = build_diagnostic_report(context, "unknown exception");
    if (!report_path.empty()) {
      (void)fs::write_text_file_atomic(report_path, report);
    }
    return make_error(ErrorCode::Internal, "unknown exception in " + context);
  }
}

#if defined(__linux__)
namespace {

int g_crash_fd = -1;
struct sigaction g_previous[4];
bool g_installed = false;
const int kSignals[4] = {SIGSEGV, SIGABRT, SIGFPE, SIGILL};

// Atomic publication (review finding D-5): the handler writes to a temp
// file, fsyncs, then rename(2)s over the final path. Paths live in fixed
// buffers so the handler never allocates.
char g_tmp_path[4096] = {};
char g_final_path[4096] = {};
// Single-writer claim (review finding D-9): exactly one crashing thread
// writes the report; others re-raise immediately.
std::atomic<bool> g_crash_claimed{false};
std::uintptr_t g_module_end = 0;

const char* signal_name(int sig) {
  switch (sig) {
    case SIGSEGV: return "SIGSEGV";
    case SIGABRT: return "SIGABRT";
    case SIGFPE: return "SIGFPE";
    case SIGILL: return "SIGILL";
    default: return "UNKNOWN";
  }
}

void write_cstr(int fd, const char* text) {
  std::size_t length = 0;
  while (text[length] != '\0') {
    ++length;
  }
  const ssize_t written = ::write(fd, text, length);
  (void)written;
}

void write_long(int fd, long value) {
  char buffer[32];
  int pos = 31;
  buffer[pos] = '\0';
  const bool negative = value < 0;
  // Unsigned arithmetic throughout: negating LONG_MIN would be UB (D-1).
  unsigned long v = negative ? (0ul - static_cast<unsigned long>(value))
                             : static_cast<unsigned long>(value);
  if (v == 0) {
    buffer[--pos] = '0';
  }
  while (v > 0) {
    buffer[--pos] = static_cast<char>('0' + (v % 10));
    v /= 10;
  }
  if (negative) {
    buffer[--pos] = '-';
  }
  write_cstr(fd, buffer + pos);
}

void write_hex(int fd, std::uintptr_t value) {
  char buffer[20];
  int pos = 19;
  buffer[pos] = '\0';
  if (value == 0) {
    buffer[--pos] = '0';
  }
  while (value > 0) {
    const int digit = static_cast<int>(value & 0xF);
    buffer[--pos] = static_cast<char>(digit < 10 ? '0' + digit : 'a' + digit - 10);
    value >>= 4;
  }
  write_cstr(fd, "0x");
  write_cstr(fd, buffer + pos);
}

std::uintptr_t g_load_base = 0;

// Frame-pointer chain walk. Only async-signal-safe operations: pointer
// reads and integer comparisons. Guards: alignment, strictly increasing
// frame pointers (stack grows down), bounded step and frame count. A bad
// chain can still fault; the handler's recursive-fault guard then exits
// with a truthful status and no published report (atomic rename).
void write_frame_chain(int fd) {
  write_cstr(fd, "frames:\n");
  auto* frame = static_cast<std::uintptr_t*>(__builtin_frame_address(0));
  std::uintptr_t previous = 0;
  for (int i = 0; i < 32 && frame != nullptr; ++i) {
    const std::uintptr_t fp = reinterpret_cast<std::uintptr_t>(frame);
    if ((fp & 0x7u) != 0 || fp <= previous || (previous != 0 && fp - previous > (1u << 20))) {
      break;
    }
    previous = fp;
    const std::uintptr_t return_address = frame[1];
    if (return_address == 0) {
      break;
    }
    write_cstr(fd, "frame ");
    write_hex(fd, return_address);
    write_cstr(fd, "\n");
    frame = reinterpret_cast<std::uintptr_t*>(frame[0]);
  }
}

void crash_signal_handler(int sig) {
  // Recursive fault inside the handler (e.g. corrupted stack during the
  // frame walk): exit immediately; the unrenamed .tmp keeps the missing
  // report detectable and the exit status truthful.
  static thread_local bool in_handler = false;
  if (in_handler) {
    ::_exit(128 + sig);
  }
  in_handler = true;
  // Single-writer claim: concurrent crashing threads must not interleave
  // writes on the shared fd (D-9). Losers park instead of re-raising: with
  // SA_RESETHAND a loser's re-raise (or a second fault hitting the reset
  // default disposition) could kill the process before the winner's
  // rename publishes the report. The winner terminates the process.
  if (g_crash_claimed.exchange(true)) {
    for (;;) {
      ::pause();
    }
  }
  {
    const int fd = g_crash_fd;
    if (fd >= 0) {
      write_cstr(fd, "WEFTFORGE CRASH REPORT\nsignal=");
      write_cstr(fd, signal_name(sig));
      write_cstr(fd, "\ntid=");
      write_long(fd, static_cast<long>(::syscall(SYS_gettid)));
      write_cstr(fd, "\nbase=");
      write_hex(fd, g_load_base);
      write_cstr(fd, "\nend=");
      write_hex(fd, g_module_end);
      write_cstr(fd, "\n");
      write_frame_chain(fd);
      // Completion marker: distinguishes complete reports from ones
      // truncated by a fault inside the handler (D-4).
      write_cstr(fd, "end_of_report\n");
      (void)::fsync(fd);
      // Atomic publication (D-5); rename is async-signal-safe. On failure
      // the .tmp file remains for manual recovery.
      (void)::rename(g_tmp_path, g_final_path);
    }
  }
  // Die by the original signal so the exit status is truthful. The
  // handler mask blocks handled signals, so unblock before re-raising.
  sigset_t unblock;
  sigemptyset(&unblock);
  sigaddset(&unblock, sig);
  ::sigprocmask(SIG_UNBLOCK, &unblock, nullptr);
  ::signal(sig, SIG_DFL);
  ::raise(sig);
  ::_exit(128 + sig);  // unreachable unless raise is blocked
}

}  // namespace

// Records the main module's [base, end) mapping from /proc/self/maps so
// post-processing can tell module frames from shared-library frames (D-3).
// Runs in safe context at install time.
void record_module_range() {
  const std::uintptr_t self = reinterpret_cast<std::uintptr_t>(&install_crash_handler);
  Dl_info info {};
  if (::dladdr(reinterpret_cast<void*>(&install_crash_handler), &info) != 0 &&
      info.dli_fbase != nullptr) {
    g_load_base = reinterpret_cast<std::uintptr_t>(info.dli_fbase);
  }
  g_module_end = 0;
  const int fd = ::open("/proc/self/maps", O_RDONLY);
  if (fd < 0) {
    return;
  }
  char buffer[65536];
  std::string maps;
  ssize_t read_count = 0;
  while ((read_count = ::read(fd, buffer, sizeof(buffer))) > 0) {
    maps.append(buffer, static_cast<std::size_t>(read_count));
  }
  ::close(fd);
  std::size_t pos = 0;
  while (pos < maps.size()) {
    const std::size_t line_end = maps.find('\n', pos);
    const std::string line =
        maps.substr(pos, line_end == std::string::npos ? std::string::npos : line_end - pos);
    pos = line_end == std::string::npos ? maps.size() : line_end + 1;
    const std::size_t dash = line.find('-');
    const std::size_t space = line.find(' ');
    if (dash == std::string::npos || space == std::string::npos || space < dash) {
      continue;
    }
    const std::uintptr_t start = std::stoull(line.substr(0, dash), nullptr, 16);
    const std::uintptr_t end = std::stoull(line.substr(dash + 1, space - dash - 1), nullptr, 16);
    if (self >= start && self < end) {
      if (g_load_base == 0 || start < g_load_base) {
        g_load_base = start;
      }
      g_module_end = std::max(g_module_end, end);
    }
  }
}

Status install_crash_handler(const std::string& report_path) {
  if (g_installed) {
    return make_error(ErrorCode::AlreadyExists, "crash handler already installed");
  }
  const std::string tmp_path = report_path + ".tmp";
  if (tmp_path.size() >= sizeof(g_tmp_path) || report_path.size() >= sizeof(g_final_path)) {
    return make_error(ErrorCode::InvalidArgument, "crash report path too long: " + report_path);
  }
  const int fd = ::open(tmp_path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
  if (fd < 0) {
    return make_error(ErrorCode::IoError, "cannot open crash report file: " + tmp_path);
  }
  std::snprintf(g_tmp_path, sizeof(g_tmp_path), "%s", tmp_path.c_str());
  std::snprintf(g_final_path, sizeof(g_final_path), "%s", report_path.c_str());
  g_crash_fd = fd;
  g_crash_claimed.store(false);
  record_module_range();
  struct sigaction action {};
  action.sa_handler = &crash_signal_handler;
  sigemptyset(&action.sa_mask);
  for (const int sig : kSignals) {
    sigaddset(&action.sa_mask, sig);  // no re-entry from handled signals (D-2)
  }
  // No SA_RESETHAND: the handler must stay installed so concurrent
  // crashing threads enter it and park on the single-writer claim instead
  // of hitting the default disposition mid-write (see handler comment).
  action.sa_flags = 0;
  for (int i = 0; i < 4; ++i) {
    if (::sigaction(kSignals[i], &action, &g_previous[i]) != 0) {
      // Roll back signals installed so far (D-10).
      for (int j = 0; j < i; ++j) {
        ::sigaction(kSignals[j], &g_previous[j], nullptr);
      }
      ::close(fd);
      g_crash_fd = -1;
      return make_error(ErrorCode::Internal, "sigaction failed");
    }
  }
  g_installed = true;
  return ok_status();
}

void uninstall_crash_handler() {
  if (!g_installed) {
    return;
  }
  for (int i = 0; i < 4; ++i) {
    ::sigaction(kSignals[i], &g_previous[i], nullptr);
  }
  if (g_crash_fd >= 0) {
    ::close(g_crash_fd);
    g_crash_fd = -1;
  }
  (void)::unlink(g_tmp_path);
  g_installed = false;
}

bool crash_handler_installed() { return g_installed; }

#else

Status install_crash_handler(const std::string& /*report_path*/) {
  return make_error(ErrorCode::Internal, "crash handler unsupported on this platform");
}
void uninstall_crash_handler() {}
bool crash_handler_installed() { return false; }

#endif

}  // namespace wf
