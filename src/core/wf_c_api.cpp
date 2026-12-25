// Shuttleforge stable C ABI implementation (R0 seed).
// See docs/design/RUST_SUPPORT_SPEC.md. Every export is exception-proof:
// C++ exceptions never cross this boundary.

#include "weftforge/c_api/wf_c_api.h"

#include <cmath>
#include <cstdio>

#include "weftforge/build_info.h"
#include "weftforge/core/log.h"

namespace {

bool parse_engine_version(uint32_t* major, uint32_t* minor, uint32_t* patch) {
  unsigned a = 0, b = 0, c = 0;
  if (std::sscanf(wf::build_info::kVersion, "%u.%u.%u", &a, &b, &c) != 3) {
    return false;
  }
  if (major != nullptr) *major = a;
  if (minor != nullptr) *minor = b;
  if (patch != nullptr) *patch = c;
  return true;
}

}  // namespace

extern "C" {

uint32_t wf_c_api_version(void) { return WF_C_API_VERSION; }

wf_status wf_engine_version(uint32_t* major, uint32_t* minor, uint32_t* patch) {
  try {
    return parse_engine_version(major, minor, patch) ? WF_OK : WF_ERR_INTERNAL;
  } catch (...) {
    return WF_ERR_INTERNAL;
  }
}

const char* wf_engine_version_string(void) { return wf::build_info::kVersion; }

wf_status wf_log(wf_log_level level, const char* category, const char* message) {
  if (category == nullptr || message == nullptr) {
    return WF_ERR_INVALID_ARGUMENT;
  }
  if (level < WF_LOG_TRACE || level > WF_LOG_FATAL) {
    return WF_ERR_INVALID_ARGUMENT;
  }
  try {
    wf::Logger::instance().log(static_cast<wf::LogLevel>(level), category, message);
    return WF_OK;
  } catch (...) {
    return WF_ERR_INTERNAL;
  }
}

float wf_vec3_dot(wf_vec3 a, wf_vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

float wf_vec3_length(wf_vec3 v) { return std::sqrt(wf_vec3_dot(v, v)); }

}  // extern "C"
