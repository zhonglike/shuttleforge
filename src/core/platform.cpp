#include "weftforge/core/platform.h"

#include <bit>
#include <sstream>
#include <thread>

#include "weftforge/build_info.h"

#if defined(__linux__) || defined(__APPLE__)
#include <sys/utsname.h>
#endif

namespace wf {
namespace {

std::string compile_time_os() {
#if defined(_WIN32)
  return "Windows";
#elif defined(__APPLE__)
  return "macOS";
#elif defined(__linux__)
  return "Linux";
#else
  return "Unknown";
#endif
}

std::string compile_time_arch() {
#if defined(__x86_64__) || defined(_M_X64)
  return "x86_64";
#elif defined(__aarch64__) || defined(_M_ARM64)
  return "aarch64";
#elif defined(__i386__) || defined(_M_IX86)
  return "x86";
#else
  return "unknown";
#endif
}

std::string runtime_os_version() {
#if defined(__linux__) || defined(__APPLE__)
  struct utsname info {};
  if (::uname(&info) == 0) {
    std::ostringstream out;
    out << info.sysname << ' ' << info.release;
    return out.str();
  }
  return "";
#else
  return "";
#endif
}

}  // namespace

PlatformInfo detect_platform() {
  PlatformInfo info;
  info.os_name = compile_time_os();
  info.os_version = runtime_os_version();
  info.arch = compile_time_arch();
  info.compiler = build_info::kCompiler;
  info.cpu_cores = std::thread::hardware_concurrency();
  info.little_endian = (std::endian::native == std::endian::little);
  info.build_type = build_info::kBuildType;
  return info;
}

std::string platform_summary(const PlatformInfo& info) {
  std::ostringstream out;
  out << info.os_name << " (" << info.arch << "), " << info.cpu_cores << " cores, "
      << info.compiler << ", " << info.build_type << " build";
  if (!info.os_version.empty()) {
    out << ", kernel " << info.os_version;
  }
  out << ", " << (info.little_endian ? "little-endian" : "big-endian");
  return out.str();
}

}  // namespace wf
