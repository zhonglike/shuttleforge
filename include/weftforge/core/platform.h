#pragma once

// WEFTFORGE core: platform detection.
//
// All platform differences enter the engine through this module (and the
// platform abstraction built on it in later milestones). Game and editor
// code must not scatter #ifdef platform checks; they query PlatformInfo.

#include <cstdint>
#include <string>

namespace wf {

struct PlatformInfo {
  std::string os_name;       // e.g. "Linux", "Windows", "macOS"
  std::string os_version;    // runtime version string, may be empty
  std::string arch;          // e.g. "x86_64", "aarch64"
  std::string compiler;      // e.g. "GCC 13.3.0"
  std::uint32_t cpu_cores = 0;
  bool little_endian = true;
  std::string build_type;    // from build_info, e.g. "Release"
};

// Detects the current platform from compile-time macros and runtime queries.
PlatformInfo detect_platform();

// One-line human-readable summary for logs and diagnostics.
std::string platform_summary(const PlatformInfo& info);

}  // namespace wf
