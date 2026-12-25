#pragma once

// Shuttleforge AICL runtime bridge (2026-12-25, A1 true embedding).
//
// Implements IAiclInterpreter against the vendored AICL 0.2.8
// runtime (third_party/aicl/, registered in docs/DEPENDENCIES.md).
// Built only when WF_ENABLE_AICL=ON (default ON: owner's own
// language, no external dependency; OFF trims it from the build).
//
// Safety model (A1):
//  - Each run executes on a worker thread with the sandbox timeout
//    from HostBindings limits. On timeout the host sets the VM
//    cancel flag; the vendored VM checks it every 1024 instructions
//    and raises uncatchable E_TIMEOUT -> AICL_SANDBOX_TIMEOUT. A
//    script stuck in a blocking builtin past the grace period is
//    detached (shared state kept alive) and still reported as
//    timeout — the engine thread never hangs on a script.
//  - File builtins (read_file/write_file/append_file/read_data/
//    write_data/file_exists) are replaced with whitelist versions
//    confined to the script directory tree; escapes (../, absolute
//    paths outside) are named-denied AICL_SANDBOX_PATH_DENIED.
//    IMPORT is confined the same way via Runtime.fileRoot.
//  - Dangerous stdlib builtins are replaced with named denials in
//    engine embedding: exit (would kill the engine), env (secret
//    leak), input (blocks), parallel_map/__parallel_for (threads
//    would race the ECS + thread_local Runtime), ai_ask/aiapi
//    (AI channel is policy-gated; offline default denies).
//  - Runtime.networkOn/intensity are driven by AiPolicy; default
//    offline, ASK/THINK/AIAPI named-denied before execution.
//  - Multi-world limit: AICL keeps a thread_local Runtime* g_rt.
//    One interpreter per thread; parallel worlds on separate
//    threads each need their own interpreter+HostBindings, and
//    host bindings (ECS) are not internally synchronized — the
//    caller serializes. Parallel multi-world is NOT_VERIFIED.

#include <memory>
#include <string>

#include "weftforge/framework/aicl_host.h"

namespace wf::aicl_host {

// script_dir: whitelist root for file IO / IMPORT. Empty = directory
// of each script being run.
std::unique_ptr<IAiclInterpreter> make_aicl_interpreter(
    std::string script_dir = "");

}  // namespace wf::aicl_host
