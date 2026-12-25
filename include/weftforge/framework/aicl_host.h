#pragma once

// Shuttleforge AICL host adapter (2026-12-25, A0).
//
// AICL is the owner's own language (~/workspace/aicl, .aijs/.aicl are
// the exact same format). This header is the engine side of the
// boundary: script validation, the host binding table (engine.log /
// entity.spawn / transform.set ... mapped onto the ECS software
// layer and the C ABI log), the AI-instruction channel policy
// (offline by default, online calls named-denied, keys never stored
// or logged, intensity defaults to HIGH), and sandbox limits.
//
// Honest scope: this header does NOT vendor or link the AICL
// runtime. Real execution goes through IAiclInterpreter, which a
// bridge TU implements against the AICL sources (lex/parse/compile/
// runChunk + BuiltinFn host registration — verified embeddable
// 2026-12-25, see docs/design/AICL_SUPPORT_SPEC.md). Until that
// bridge is registered as a dependency and built in-tree, in-engine
// AICL execution is NOT_VERIFIED; the adapter logic itself is
// unit-tested, and an out-of-tree bridge run is recorded in the
// spec. The AICL VM has no step/fuel limit today, so step limits
// here meter host-binding calls and script size, not VM bytecode
// steps — named as a gap, not papered over.

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/framework/ecs.h"

namespace wf::aicl_host {

enum class AiclError {
  None,
  BadExtension,       // not .aicl / .aijs
  EmptySource,
  SourceTooLarge,
  BinarySource,       // NUL byte in source
  AiOnlineDenied,     // ASK/THINK/AIAPI while offline (default)
  SandboxStepLimit,   // host-call budget exhausted
  SandboxMemoryLimit,
  SandboxTimeout,
  SandboxPathDenied,   // file/import outside script-dir whitelist (A1)
  UnknownBinding,
  BadArgCount,
  BadArgType,
  StaleEntity,
  InterpreterMissing,  // no IAiclInterpreter registered (A0 default)
  ScriptError,         // interpreter reported a script failure
};

inline const char* aicl_error_name(AiclError e) {
  switch (e) {
    case AiclError::None: return "AICL_OK";
    case AiclError::BadExtension: return "AICL_BAD_EXTENSION";
    case AiclError::EmptySource: return "AICL_EMPTY_SOURCE";
    case AiclError::SourceTooLarge: return "AICL_SOURCE_TOO_LARGE";
    case AiclError::BinarySource: return "AICL_BINARY_SOURCE";
    case AiclError::AiOnlineDenied: return "AICL_AI_ONLINE_DENIED";
    case AiclError::SandboxStepLimit: return "AICL_SANDBOX_STEP_LIMIT";
    case AiclError::SandboxMemoryLimit: return "AICL_SANDBOX_MEMORY_LIMIT";
    case AiclError::SandboxTimeout: return "AICL_SANDBOX_TIMEOUT";
    case AiclError::SandboxPathDenied: return "AICL_SANDBOX_PATH_DENIED";
    case AiclError::UnknownBinding: return "AICL_UNKNOWN_BINDING";
    case AiclError::BadArgCount: return "AICL_BAD_ARG_COUNT";
    case AiclError::BadArgType: return "AICL_BAD_ARG_TYPE";
    case AiclError::StaleEntity: return "AICL_STALE_ENTITY";
    case AiclError::InterpreterMissing: return "AICL_INTERPRETER_MISSING";
    case AiclError::ScriptError: return "AICL_SCRIPT_ERROR";
  }
  return "AICL_?";
}

// Minimal value crossing the host boundary (mirrors AICL Value kinds
// the engine bindings use; arrays/objects stay script-side).
struct Value {
  enum class Type { Null, Bool, Int, Float, Text } type = Type::Null;
  bool b = false;
  std::int64_t i = 0;
  double f = 0.0;
  std::string s;
  static Value null() { return Value{}; }
  static Value boolean(bool v) { Value x; x.type = Type::Bool; x.b = v; return x; }
  static Value integer(std::int64_t v) { Value x; x.type = Type::Int; x.i = v; return x; }
  static Value real(double v) { Value x; x.type = Type::Float; x.f = v; return x; }
  static Value text(std::string v) { Value x; x.type = Type::Text; x.s = std::move(v); return x; }
  bool is_number() const { return type == Type::Int || type == Type::Float; }
  double as_double() const { return type == Type::Int ? static_cast<double>(i) : f; }
};

// ---- AI channel policy -------------------------------------------
// AICL intensity levels (SPEC: LOW..MAX, default HIGH; ULTRA exists
// in stdlib constants and maps to Max here).
enum class Intensity { Low, Medium, High, Max };

inline const char* intensity_name(Intensity v) {
  switch (v) {
    case Intensity::Low: return "LOW";
    case Intensity::Medium: return "MEDIUM";
    case Intensity::High: return "HIGH";
    case Intensity::Max: return "MAX";
  }
  return "HIGH";
}

inline std::optional<Intensity> parse_intensity(const std::string& raw) {
  std::string up;
  for (char c : raw) up += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  if (up == "LOW") return Intensity::Low;
  if (up == "MEDIUM") return Intensity::Medium;
  if (up == "HIGH") return Intensity::High;
  if (up == "MAX" || up == "ULTRA") return Intensity::Max;
  return std::nullopt;
}

struct AiPolicy {
  bool online_allowed = false;          // default offline (AICL SPEC)
  Intensity intensity = Intensity::High;
  // Deliberately no api-key field: keys live only inside the AICL
  // runtime's memory (AIAPI directive) and never enter engine state,
  // files, or logs. authorize() only decides allow/deny.
  AiclError authorize(const std::string& /*kind*/) const {
    return online_allowed ? AiclError::None : AiclError::AiOnlineDenied;
  }
};

// Redact anything key-shaped before it can reach a log line.
inline std::string redact_secrets(std::string text) {
  const std::string marker = "sk-";
  std::size_t pos = 0;
  while ((pos = text.find(marker, pos)) != std::string::npos) {
    std::size_t end = pos + marker.size();
    while (end < text.size() &&
           (std::isalnum(static_cast<unsigned char>(text[end])) ||
            text[end] == '-' || text[end] == '_'))
      ++end;
    if (end > pos + marker.size() + 3) {
      text.replace(pos, end - pos, "sk-***");
      pos += 6;
    } else {
      pos = end;
    }
  }
  return text;
}

// ---- sandbox ------------------------------------------------------
struct SandboxLimits {
  std::uint64_t max_host_calls = 100000;   // metered binding calls
  std::size_t max_source_bytes = 1u << 20; // 1 MiB script cap
  std::size_t max_memory_bytes = 16u << 20;
  std::int64_t timeout_ms = 1000;
};

class SandboxMeter {
 public:
  explicit SandboxMeter(SandboxLimits limits) : limits_(limits) {}
  void begin() {
    host_calls_ = 0;
    memory_bytes_ = 0;
    start_ = std::chrono::steady_clock::now();
    begun_ = true;
  }
  AiclError charge_host_call() {
    if (++host_calls_ > limits_.max_host_calls)
      return AiclError::SandboxStepLimit;
    return check_timeout();
  }
  AiclError charge_memory(std::size_t bytes) {
    memory_bytes_ += bytes;
    if (memory_bytes_ > limits_.max_memory_bytes)
      return AiclError::SandboxMemoryLimit;
    return AiclError::None;
  }
  AiclError check_timeout() const {
    if (!begun_) return AiclError::None;
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                             std::chrono::steady_clock::now() - start_)
                             .count();
    return elapsed > limits_.timeout_ms ? AiclError::SandboxTimeout
                                         : AiclError::None;
  }
  std::uint64_t host_calls() const { return host_calls_; }
  const SandboxLimits& limits() const { return limits_; }

 private:
  SandboxLimits limits_;
  std::uint64_t host_calls_ = 0;
  std::size_t memory_bytes_ = 0;
  std::chrono::steady_clock::time_point start_{};
  bool begun_ = false;
};

// ---- script validation -------------------------------------------
struct ScriptInfo {
  bool uses_ai = false;       // ASK / THINK / AIAPI present
  bool sets_api_key = false;  // AIAPI(...) with a key-shaped literal
};

inline std::string lower_ext(const std::string& path) {
  const auto dot = path.find_last_of('.');
  if (dot == std::string::npos) return {};
  std::string ext = path.substr(dot);
  for (char& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return ext;
}

// .aicl and .aijs are the exact same format (AICL SPEC highest
// priority); both accepted, everything else named-rejected.
inline AiclError validate_script(const std::string& path,
                                 const std::string& source,
                                 const SandboxLimits& limits,
                                 ScriptInfo* info = nullptr) {
  const std::string ext = lower_ext(path);
  if (ext != ".aicl" && ext != ".aijs") return AiclError::BadExtension;
  if (source.empty()) return AiclError::EmptySource;
  if (source.size() > limits.max_source_bytes)
    return AiclError::SourceTooLarge;
  if (source.find('\0') != std::string::npos) return AiclError::BinarySource;
  if (info) {
    info->uses_ai = source.find("ASK ") != std::string::npos ||
                    source.find("THINK ") != std::string::npos ||
                    source.find("AIAPI") != std::string::npos;
    info->sets_api_key = source.find("sk-") != std::string::npos;
  }
  return AiclError::None;
}

// ---- host bindings -------------------------------------------------
struct ScriptTransform {
  double x = 0.0, y = 0.0, z = 0.0;
};

using BindingFn =
    std::function<std::pair<Value, AiclError>(const std::vector<Value>&)>;

class HostBindings {
 public:
  HostBindings(ecs::World& world, AiPolicy policy = {},
               SandboxLimits limits = {})
      : world_(world), policy_(policy), meter_(limits) {
    world_.register_component<ScriptTransform>("wf.ScriptTransform");
    install();
  }

  // Dotted spec name -> AICL global name.
  static const std::map<std::string, std::string>& name_map() {
    static const std::map<std::string, std::string> m = {
        {"engine.log", "ENGINE_LOG"},
        {"entity.spawn", "ENTITY_SPAWN"},
        {"entity.destroy", "ENTITY_DESTROY"},
        {"entity.alive", "ENTITY_ALIVE"},
        {"transform.set", "TRANSFORM_SET"},
        {"transform.get", "TRANSFORM_GET"},
        {"ai.think", "AI_THINK"},
    };
    return m;
  }

  std::vector<std::string> binding_names() const {
    std::vector<std::string> out;
    for (const auto& kv : table_) out.push_back(kv.first);
    return out;
  }

  std::pair<Value, AiclError> call(const std::string& aicl_name,
                                   const std::vector<Value>& args) {
    const auto it = table_.find(aicl_name);
    if (it == table_.end()) return {Value::null(), AiclError::UnknownBinding};
    if (const AiclError e = meter_.charge_host_call(); e != AiclError::None)
      return {Value::null(), e};
    return it->second(args);
  }

  void begin_run() { meter_.begin(); }
  const std::vector<std::string>& log_lines() const { return log_; }
  const AiPolicy& policy() const { return policy_; }
  SandboxMeter& meter() { return meter_; }

  // Entity handle packing for script side: (generation<<32)|index.
  static std::int64_t pack(ecs::Entity e) {
    return static_cast<std::int64_t>(
        (static_cast<std::uint64_t>(e.generation) << 32) | e.index);
  }
  static ecs::Entity unpack(std::int64_t v) {
    const auto u = static_cast<std::uint64_t>(v);
    return ecs::Entity{static_cast<std::uint32_t>(u & 0xffffffffu),
                       static_cast<std::uint32_t>(u >> 32)};
  }

 private:
  void install() {
    table_["ENGINE_LOG"] = [this](const std::vector<Value>& a) {
      if (a.size() != 1) return err(AiclError::BadArgCount);
      if (a[0].type != Value::Type::Text) return err(AiclError::BadArgType);
      log_.push_back(redact_secrets(a[0].s));
      return ok(Value::boolean(true));
    };
    table_["ENTITY_SPAWN"] = [this](const std::vector<Value>& a) {
      if (!a.empty()) return err(AiclError::BadArgCount);
      const ecs::Entity e = world_.create();
      world_.emplace<ScriptTransform>(e, ScriptTransform{});
      return ok(Value::integer(pack(e)));
    };
    table_["ENTITY_DESTROY"] = [this](const std::vector<Value>& a) {
      if (a.size() != 1) return err(AiclError::BadArgCount);
      if (a[0].type != Value::Type::Int) return err(AiclError::BadArgType);
      if (world_.destroy(unpack(a[0].i)) != ecs::EcsError::None)
        return err(AiclError::StaleEntity);
      return ok(Value::boolean(true));
    };
    table_["ENTITY_ALIVE"] = [this](const std::vector<Value>& a) {
      if (a.size() != 1) return err(AiclError::BadArgCount);
      if (a[0].type != Value::Type::Int) return err(AiclError::BadArgType);
      return ok(Value::boolean(world_.alive(unpack(a[0].i))));
    };
    table_["TRANSFORM_SET"] = [this](const std::vector<Value>& a) {
      if (a.size() != 4) return err(AiclError::BadArgCount);
      if (a[0].type != Value::Type::Int || !a[1].is_number() ||
          !a[2].is_number() || !a[3].is_number())
        return err(AiclError::BadArgType);
      const ecs::Entity e = unpack(a[0].i);
      if (!world_.alive(e)) return err(AiclError::StaleEntity);
      world_.upsert<ScriptTransform>(
          e, ScriptTransform{a[1].as_double(), a[2].as_double(),
                             a[3].as_double()});
      return ok(Value::boolean(true));
    };
    table_["TRANSFORM_GET"] = [this](const std::vector<Value>& a) {
      if (a.size() != 2) return err(AiclError::BadArgCount);
      if (a[0].type != Value::Type::Int || a[1].type != Value::Type::Text)
        return err(AiclError::BadArgType);
      const ecs::Entity e = unpack(a[0].i);
      if (!world_.alive(e)) return err(AiclError::StaleEntity);
      const ScriptTransform* t = world_.get<ScriptTransform>(e);
      if (!t) return err(AiclError::StaleEntity);
      if (a[1].s == "x") return ok(Value::real(t->x));
      if (a[1].s == "y") return ok(Value::real(t->y));
      if (a[1].s == "z") return ok(Value::real(t->z));
      return err(AiclError::BadArgType);
    };
    // AI channel: policy-gated. Offline (default) named-denies before
    // any interpreter/network work; online execution is the bridge's
    // job and still NOT_VERIFIED in-engine.
    table_["AI_THINK"] = [this](const std::vector<Value>& a) {
      if (a.size() != 1) return err(AiclError::BadArgCount);
      if (const AiclError e = policy_.authorize("THINK");
          e != AiclError::None)
        return err(e);
      return err(AiclError::InterpreterMissing);
    };
  }

  static std::pair<Value, AiclError> ok(Value v) {
    return {std::move(v), AiclError::None};
  }
  static std::pair<Value, AiclError> err(AiclError e) {
    return {Value::null(), e};
  }

  ecs::World& world_;
  AiPolicy policy_;
  SandboxMeter meter_;
  std::map<std::string, BindingFn> table_;
  std::vector<std::string> log_;
};

// ---- interpreter boundary -----------------------------------------
// A bridge TU implements this against the AICL runtime sources and
// registers every HostBindings name as an AICL BuiltinFn global.
struct RunResult {
  AiclError error = AiclError::None;
  std::string message;  // redacted before logging by caller contract
};

class IAiclInterpreter {
 public:
  virtual ~IAiclInterpreter() = default;
  virtual RunResult run(const std::string& path, const std::string& source,
                        HostBindings& host) = 0;
};

// A0 entry point: validate, gate AI use against policy, then run via
// the registered interpreter — or named-deny when none is linked.
inline RunResult run_script(const std::string& path,
                            const std::string& source, HostBindings& host,
                            IAiclInterpreter* interpreter) {
  ScriptInfo info;
  if (const AiclError e =
          validate_script(path, source, host.meter().limits(), &info);
      e != AiclError::None)
    return {e, aicl_error_name(e)};
  if (info.uses_ai) {
    if (const AiclError e = host.policy().authorize("ASK/THINK/AIAPI");
        e != AiclError::None)
      return {e, aicl_error_name(e)};
  }
  if (!interpreter)
    return {AiclError::InterpreterMissing,
            aicl_error_name(AiclError::InterpreterMissing)};
  host.begin_run();
  RunResult r = interpreter->run(path, source, host);
  r.message = redact_secrets(r.message);
  return r;
}

}  // namespace wf::aicl_host
