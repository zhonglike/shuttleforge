/* Shuttleforge stable C ABI (R0 seed).
 *
 * This header is the ONLY cross-language contract for Rust (and future
 * language) bindings. See docs/design/RUST_SUPPORT_SPEC.md.
 *
 * Rules:
 *  - Pure C99-compatible declarations; no C++ types cross this boundary.
 *  - Functions never throw and never longjmp; failures return wf_status.
 *  - Strings are UTF-8, NUL-terminated. Pointers passed in are only
 *    required to stay valid for the duration of the call. Pointers
 *    returned are engine-owned (static storage); callers must not free
 *    or modify them.
 *  - WF_C_API_VERSION only increases on breaking changes. Additive
 *    changes (new functions, enum values appended at the end) keep the
 *    version. Cross-boundary structs start with uint32_t struct_size.
 */
#ifndef WEFTFORGE_C_API_WF_C_API_H
#define WEFTFORGE_C_API_WF_C_API_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define WF_C_API_VERSION 1u

typedef enum wf_status {
  WF_OK = 0,
  WF_ERR_INVALID_ARGUMENT = 1,
  WF_ERR_PLUGIN_PANIC = 2, /* reserved: Rust panic caught at boundary */
  WF_ERR_INTERNAL = 3
} wf_status;

/* Log levels, values match wf::LogLevel ordering. */
typedef enum wf_log_level {
  WF_LOG_TRACE = 0,
  WF_LOG_DEBUG = 1,
  WF_LOG_INFO = 2,
  WF_LOG_WARN = 3,
  WF_LOG_ERROR = 4,
  WF_LOG_FATAL = 5
} wf_log_level;

typedef struct wf_vec3 {
  float x;
  float y;
  float z;
} wf_vec3;

/* Version of this C ABI (WF_C_API_VERSION the engine was built with). */
uint32_t wf_c_api_version(void);

/* Engine semantic version components. Any out pointer may be NULL.
 * Returns WF_OK. */
wf_status wf_engine_version(uint32_t* major, uint32_t* minor, uint32_t* patch);

/* Engine version string, e.g. "0.6.0". Engine-owned static storage. */
const char* wf_engine_version_string(void);

/* Forward one log line to the engine logger (thread-safe).
 * category and message must be non-NULL UTF-8; level must be a valid
 * wf_log_level. Returns WF_ERR_INVALID_ARGUMENT otherwise. */
wf_status wf_log(wf_log_level level, const char* category, const char* message);

/* Pure math POD helpers (binding self-test surface). */
float wf_vec3_dot(wf_vec3 a, wf_vec3 b);
float wf_vec3_length(wf_vec3 v);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* WEFTFORGE_C_API_WF_C_API_H */
