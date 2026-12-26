#pragma once

// Windows portability shim for the POSIX measurement helpers used
// by the framework batch tests (Windows-host verify
// 2026-12-26, internal Windows verify report).
//
// On Linux this header is a no-op: the real <sys/resource.h>,
// <sched.h> and clock_gettime are used exactly as before. On
// Windows it provides the small surface that a few batch tests
// declare unguarded (rusage r0/r1, cpu_set_t saved, clockid_t
// arms, one getrusage cost loop, one clock_getres call):
//
//   * struct rusage with zero-initialised fields and
//     getrusage() returning -1 (no data; deltas stay zero,
//     exactly the values the guarded helpers already report
//     off Linux -- no gate or threshold is changed);
//   * clock_gettime()/clock_getres() backed by
//     std::chrono::steady_clock (system_clock for
//     CLOCK_REALTIME). This is a monotonic wall clock, not a
//     thread-CPU clock; the b62 clock-mechanism arms therefore
//     measure the same underlying clock on Windows and must be
//     read as such;
//   * sched_getcpu() returning -1 (unknown CPU, the same
//     sentinel the guarded call sites use off Linux);
//   * cpu_set_t as an opaque blob (affinity calls stay
//     __linux__-guarded at the call sites).
//
// Include after the standard headers and before the weftforge
// headers in the batch test TUs that need it.

#if defined(_WIN32)

#include <chrono>
#include <cstdint>
#include <time.h>

// ru_utime/ru_stime must be the real winsock2 timeval: batch
// tests pass them to lambdas taking const timeval&, and an
// anonymous look-alike struct does not convert (Windows-host
// reverify 2026-12-26, batch58/59 C2664). This mirrors the
// minimal patch proven on the Windows-host copy.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>

struct rusage {
  timeval ru_utime{};
  timeval ru_stime{};
  long ru_maxrss = 0;
  long ru_ixrss = 0;
  long ru_idrss = 0;
  long ru_isrss = 0;
  long ru_minflt = 0;
  long ru_majflt = 0;
  long ru_nswap = 0;
  long ru_inblock = 0;
  long ru_oublock = 0;
  long ru_msgsnd = 0;
  long ru_msgrcv = 0;
  long ru_nsignals = 0;
  long ru_nvcsw = 0;
  long ru_nivcsw = 0;
};

#ifndef RUSAGE_SELF
inline constexpr int RUSAGE_SELF = 0;
#endif
#ifndef RUSAGE_CHILDREN
inline constexpr int RUSAGE_CHILDREN = -1;
#endif
#ifndef RUSAGE_THREAD
inline constexpr int RUSAGE_THREAD = 1;
#endif

inline int getrusage(int /*who*/, struct rusage* usage) {
  if (usage != nullptr) *usage = rusage{};
  return -1;
}

using clockid_t = int;
#ifndef CLOCK_REALTIME
inline constexpr clockid_t CLOCK_REALTIME = 0;
#endif
#ifndef CLOCK_MONOTONIC
inline constexpr clockid_t CLOCK_MONOTONIC = 1;
#endif
#ifndef CLOCK_PROCESS_CPUTIME_ID
inline constexpr clockid_t CLOCK_PROCESS_CPUTIME_ID = 2;
#endif
#ifndef CLOCK_THREAD_CPUTIME_ID
inline constexpr clockid_t CLOCK_THREAD_CPUTIME_ID = 3;
#endif
#ifndef CLOCK_MONOTONIC_RAW
inline constexpr clockid_t CLOCK_MONOTONIC_RAW = 4;
#endif

inline int clock_gettime(clockid_t id, struct timespec* ts) {
  if (ts == nullptr) return -1;
  const std::int64_t ns =
      id == CLOCK_REALTIME
          ? std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::system_clock::now().time_since_epoch())
                .count()
          : std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::steady_clock::now().time_since_epoch())
                .count();
  ts->tv_sec = static_cast<time_t>(ns / 1000000000LL);
  ts->tv_nsec = static_cast<long>(ns % 1000000000LL);
  return 0;
}

inline int clock_getres(clockid_t /*id*/, struct timespec* ts) {
  if (ts == nullptr) return -1;
  // steady_clock period on MSVC is 100ns ticks; report the
  // chrono period honestly instead of a fabricated 1ns.
  constexpr std::int64_t den =
      static_cast<std::int64_t>(std::chrono::steady_clock::period::den);
  constexpr std::int64_t num =
      static_cast<std::int64_t>(std::chrono::steady_clock::period::num);
  const std::int64_t ns = num * 1000000000LL / den;
  ts->tv_sec = static_cast<time_t>(ns / 1000000000LL);
  ts->tv_nsec = static_cast<long>(ns % 1000000000LL);
  return 0;
}

inline int sched_getcpu() { return -1; }

struct cpu_set_t {
  unsigned long long __bits[16] = {};
};

#endif  // defined(_WIN32)
