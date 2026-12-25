// Shuttleforge AICL runtime bridge implementation (A1, 2026-12-25).
// See include/weftforge/framework/aicl_runtime.h for the safety model.

#include "weftforge/framework/aicl_runtime.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <future>
#include <thread>
#include <utility>

#include "aicl.hpp"  // vendored AICL 0.2.8 (third_party/aicl)

namespace wf::aicl_host {
namespace {

namespace fs = std::filesystem;

Value from_aicl(const aicl::Value& v) {
  switch (v.type) {
    case aicl::Value::Bool: return Value::boolean(v.b);
    case aicl::Value::Int: return Value::integer(v.i);
    case aicl::Value::Float: return Value::real(v.f);
    case aicl::Value::Text: return Value::text(v.s);
    default: return Value::null();
  }
}

aicl::Value to_aicl(const Value& v) {
  switch (v.type) {
    case Value::Type::Bool: return aicl::Value::boolean(v.b);
    case Value::Type::Int: return aicl::Value::integer(v.i);
    case Value::Type::Float: return aicl::Value::real(v.f);
    case Value::Type::Text: return aicl::Value::text(v.s);
    default: return aicl::Value::null();
  }
}

[[noreturn]] void deny(const char* code, const std::string& what, int line) {
  throw aicl::Error(code, what, what, line);
}

// Resolve `path` (relative to root when not absolute) and require it
// to stay inside root. Symlinks: weakly_canonical does not resolve
// existing symlink components fully; canonical on the parent does.
// We canonicalize the deepest existing ancestor and re-append the
// tail, so a symlinked dir inside root pointing out is still caught.
std::string whitelist_path(const std::string& root, const std::string& path,
                           int line) {
  std::error_code ec;
  fs::path root_abs = fs::weakly_canonical(fs::absolute(root, ec), ec);
  fs::path p(path);
  if (p.is_relative()) p = root_abs / p;
  fs::path existing = p;
  std::vector<fs::path> tail;
  while (!existing.empty() && !fs::exists(existing, ec)) {
    tail.push_back(existing.filename());
    existing = existing.parent_path();
  }
  fs::path resolved = existing.empty() ? root_abs
                                       : fs::canonical(existing, ec);
  if (ec) resolved = fs::weakly_canonical(p, ec);
  for (auto it = tail.rbegin(); it != tail.rend(); ++it) resolved /= *it;
  resolved = resolved.lexically_normal();
  const std::string rs = root_abs.string();
  const std::string as = resolved.string();
  if (as != rs && as.rfind(rs + "/", 0) != 0)
    deny("E_SANDBOX_PATH",
         "AICL_SANDBOX_PATH_DENIED: outside script dir: " + path, line);
  return as;
}

struct RunState {
  std::atomic<bool> cancel{false};
  aicl::Runtime runtime;
};

class AiclInterpreter final : public IAiclInterpreter {
 public:
  explicit AiclInterpreter(std::string script_dir)
      : script_dir_(std::move(script_dir)) {}

  RunResult run(const std::string& path, const std::string& source,
                HostBindings& host) override {
    // AI channel gate (also enforced by run_script; repeated here so
    // direct interpreter use cannot bypass policy).
    ScriptInfo info;
    validate_script(path, source, host.meter().limits(), &info);
    if (info.uses_ai) {
      if (const AiclError e = host.policy().authorize("ASK/THINK/AIAPI");
          e != AiclError::None)
        return {e, aicl_error_name(e)};
    }

    std::string root = script_dir_;
    if (root.empty()) {
      const auto slash = path.find_last_of('/');
      root = slash == std::string::npos ? "." : path.substr(0, slash);
      if (root.empty()) root = "/";
    }

    auto state = std::make_shared<RunState>();
    state->runtime.networkOn = host.policy().online_allowed;
    state->runtime.intensity = intensity_name(host.policy().intensity);
    state->runtime.cancelFlag = &state->cancel;
    state->runtime.fileRoot = root;

    const std::int64_t timeout_ms = host.meter().limits().timeout_ms;
    auto fut = std::async(std::launch::async,
                          [state, path, source, root, &host]() {
                            return run_on_thread(state, path, source, root,
                                                 host);
                          });
    if (fut.wait_for(std::chrono::milliseconds(timeout_ms)) ==
        std::future_status::ready) {
      return fut.get();
    }
    // Timeout: ask the VM to terminate (uncatchable E_TIMEOUT),
    // give it a grace period to unwind, then report named timeout
    // either way. If still stuck (blocking builtin), the future is
    // leaked into a detached holder so shared state outlives us;
    // the engine thread is never held hostage by a script.
    state->cancel.store(true, std::memory_order_relaxed);
    if (fut.wait_for(std::chrono::milliseconds(500)) ==
        std::future_status::ready) {
      RunResult r = fut.get();
      if (r.error == AiclError::None) r.error = AiclError::SandboxTimeout;
      if (r.message.empty())
        r.message = aicl_error_name(AiclError::SandboxTimeout);
      return r;
    }
    auto* holder = new std::future<RunResult>(std::move(fut));
    std::thread([holder]() {
      holder->wait();
      delete holder;
    }).detach();
    return {AiclError::SandboxTimeout,
            aicl_error_name(AiclError::SandboxTimeout)};
  }

 private:
  static RunResult run_on_thread(std::shared_ptr<RunState> state,
                                 const std::string& path,
                                 const std::string& source,
                                 const std::string& root,
                                 HostBindings& host) {
    aicl::g_rt = &state->runtime;
    struct Guard {
      ~Guard() { aicl::g_rt = nullptr; }
    } guard;
    try {
      auto toks = aicl::lex(source, path);
      auto ast = aicl::parse(toks, path);
      auto diags = aicl::semanticCheck(ast, path);
      if (!diags.empty()) throw diags[0];
      auto chunk = aicl::compile(ast, "<main>");
      auto globals = aicl::makeGlobals(root);
      install_host(globals, host, root);
      aicl::runChunk(chunk, globals);
      return {AiclError::None, "ok"};
    } catch (const aicl::Error& e) {
      return map_error(e);
    } catch (const std::exception& e) {
      return {AiclError::ScriptError, e.what()};
    }
  }

  static RunResult map_error(const aicl::Error& e) {
    const std::string msg = e.code + " " + e.en;
    if (e.code == "E_TIMEOUT" ||
        msg.find("AICL_SANDBOX_TIMEOUT") != std::string::npos)
      return {AiclError::SandboxTimeout, msg};
    if (e.code == "E_SANDBOX_PATH" ||
        msg.find("AICL_SANDBOX_PATH_DENIED") != std::string::npos)
      return {AiclError::SandboxPathDenied, msg};
    // Host binding denials carry the engine error name (E_HOST ...).
    for (AiclError cand :
         {AiclError::AiOnlineDenied, AiclError::SandboxStepLimit,
          AiclError::SandboxMemoryLimit, AiclError::UnknownBinding,
          AiclError::BadArgCount, AiclError::BadArgType,
          AiclError::StaleEntity, AiclError::InterpreterMissing}) {
      if (msg.find(aicl_error_name(cand)) != std::string::npos)
        return {cand, msg};
    }
    return {AiclError::ScriptError, msg};
  }

  static void install_host(aicl::GlobalsPtr g, HostBindings& host,
                           const std::string& root) {
    auto reg = [&g](const std::string& name,
                    std::function<aicl::Value(const std::vector<aicl::Value>&,
                                              int)>
                        fn) {
      auto bf = std::make_shared<aicl::BuiltinFn>();
      bf->name = name;
      bf->fn = std::move(fn);
      g->vars[name] = aicl::Value::builtinFn(bf);
    };

    // Engine host bindings (ENGINE_LOG / ENTITY_SPAWN / ...).
    for (const std::string& name : host.binding_names()) {
      reg(name, [&host, name](const std::vector<aicl::Value>& args, int line) {
        std::vector<Value> conv;
        conv.reserve(args.size());
        for (const auto& a : args) conv.push_back(from_aicl(a));
        auto [value, err] = host.call(name, conv);
        if (err != AiclError::None)
          deny("E_HOST", std::string(aicl_error_name(err)) + " in " + name,
               line);
        return to_aicl(value);
      });
    }

    // Whitelist file IO (replaces stdlib versions).
    auto text_arg = [](const std::vector<aicl::Value>& a, std::size_t i,
                       const char* fn, int line) {
      if (a.size() <= i || a[i].type != aicl::Value::Text)
        deny("E_ARGS", std::string(fn) + " needs TEXT path", line);
      return a[i].s;
    };
    reg("read_file", [root, text_arg](const std::vector<aicl::Value>& a,
                                      int line) {
      bool ok = false;
      std::string data = aicl::readFileBytes(
          whitelist_path(root, text_arg(a, 0, "read_file", line), line), ok);
      if (!ok) deny("E_FILE", "cannot read file", line);
      return aicl::Value::text(data);
    });
    reg("write_file", [root, text_arg](const std::vector<aicl::Value>& a,
                                       int line) {
      if (a.size() != 2) deny("E_ARGS", "write_file needs 2 args", line);
      if (!aicl::writeFileBytes(
              whitelist_path(root, text_arg(a, 0, "write_file", line), line),
              text_arg(a, 1, "write_file", line)))
        deny("E_FILE", "cannot write file", line);
      return aicl::Value::boolean(true);
    });
    reg("append_file", [root, text_arg](const std::vector<aicl::Value>& a,
                                        int line) {
      if (a.size() != 2) deny("E_ARGS", "append_file needs 2 args", line);
      std::string p =
          whitelist_path(root, text_arg(a, 0, "append_file", line), line);
      std::FILE* f = std::fopen(p.c_str(), "ab");
      if (!f) deny("E_FILE", "cannot append file", line);
      std::string d = text_arg(a, 1, "append_file", line);
      std::fwrite(d.data(), 1, d.size(), f);
      std::fclose(f);
      return aicl::Value::boolean(true);
    });
    reg("file_exists", [root, text_arg](const std::vector<aicl::Value>& a,
                                        int line) {
      return aicl::Value::boolean(aicl::fileExists(
          whitelist_path(root, text_arg(a, 0, "file_exists", line), line)));
    });
    reg("read_data", [root, text_arg](const std::vector<aicl::Value>& a,
                                      int line) {
      bool ok = false;
      std::string data = aicl::readFileBytes(
          whitelist_path(root, text_arg(a, 0, "read_data", line), line), ok);
      if (!ok) deny("E_FILE", "cannot read data file", line);
      return aicl::jsonParse(data, line);
    });
    reg("write_data", [root, text_arg](const std::vector<aicl::Value>& a,
                                       int line) {
      if (a.size() != 2) deny("E_ARGS", "write_data needs 2 args", line);
      if (!aicl::writeFileBytes(
              whitelist_path(root, text_arg(a, 0, "write_data", line), line),
              aicl::jsonStringify(a[1])))
        deny("E_FILE", "cannot write data file", line);
      return aicl::Value::boolean(true);
    });

    // Named denials for builtins that must not run inside the engine.
    auto denied = [&reg](const char* name, const char* why) {
      reg(name, [name, why](const std::vector<aicl::Value>&, int line) {
        deny("E_SANDBOX", std::string("AICL_SANDBOX_DENIED: ") + name +
                              " disabled in engine embedding (" + why + ")",
             line);
        return aicl::Value::null();
      });
    };
    denied("exit", "would terminate the engine process");
    denied("env", "environment may hold secrets");
    denied("input", "blocking stdin");
    denied("parallel_map", "threads race ECS/thread_local runtime");
    denied("__parallel_for", "threads race ECS/thread_local runtime");
    denied("ai_ask", "AI channel is policy-gated, offline by default");
    denied("aiapi", "keys never enter engine embedding");
    denied("sleep", "blocking; use engine timers");
  }

  std::string script_dir_;
};

}  // namespace

std::unique_ptr<IAiclInterpreter> make_aicl_interpreter(
    std::string script_dir) {
  return std::make_unique<AiclInterpreter>(std::move(script_dir));
}

}  // namespace wf::aicl_host
