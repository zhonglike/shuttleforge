#pragma once

// Shuttleforge editor step 17 (sixty-seventh cut,
// 2026-12-26): script VM panel, data layer. Script
// entries name a project-relative path, a language,
// an entry point, per-script budgets (instructions,
// memory, timeout) and the builtins the script asks
// for. AICL sources are one format under two
// extensions: .aicl and .aijs are the same format
// and are reported as such, never as two dialects.
// Builtins are allowlisted: a dangerous builtin
// (eval, process spawn, file or network access,
// FFI, environment reads, online AI calls) is
// refused by name, and so is an unknown one, so a
// typo never silently widens the surface. Enabled
// scripts together must fit the panel instruction
// and memory budgets. Online access is never
// authorised in this layer: a3_online_authorized
// is false in plain fields, a script asking to go
// online is refused by name, and request_online
// refuses unconditionally. Every field is
// range-checked and cross-field contradictions are
// refused by name (a path escaping the project, an
// extension that does not match the language, an
// entry point that is not an identifier, a budget
// over its hard cap, duplicate path-plus-entry
// pairs, enabled budgets over the panel totals).
// Edits are transactional: a refused edit leaves
// the panel untouched. Serialisation is
// deterministic (fixed field order) and
// deserialise is strict and transactional.
//
// Caliber, in plain fields: executed=false and
// a3_online_authorized=false everywhere. Nothing
// here loads, compiles or runs a script, opens a
// socket or writes files; execute and
// request_online are refused by name. Header-only;
// real-window panel rendering and real script
// execution NOT_VERIFIED.

#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace wf::editor::scriptvm67 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealScriptExecutionVerified = false;
// Online (A3) access is not authorised in the
// data layer, in plain fields, unconditionally.
inline constexpr bool kA3OnlineAuthorized = false;
inline constexpr std::size_t kMaxScripts = 512;
inline constexpr std::size_t kMaxBuiltinsPerScript = 64;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr std::size_t kMaxPathLength = 256;
inline constexpr std::uint64_t kMaxInstructionBudgetCap =
    10000000ull;
inline constexpr std::uint64_t kMaxMemoryBudgetBytesCap =
    67108864ull;  // 64 MiB
inline constexpr int kMaxTimeoutMsCap = 5000;
inline constexpr std::uint64_t kMaxTotalInstructionsCap =
    100000000ull;
inline constexpr std::uint64_t kMaxTotalMemoryBytesCap =
    268435456ull;  // 256 MiB

enum class Language { Aicl, Aijs, WfScript };

inline const char* language_name(Language language) {
  switch (language) {
    case Language::Aicl: return "aicl";
    case Language::Aijs: return "aijs";
    case Language::WfScript: return "wfscript";
  }
  return "unknown";
}

// File extension each language is authored under.
inline const char* language_extension(Language language) {
  switch (language) {
    case Language::Aicl: return ".aicl";
    case Language::Aijs: return ".aijs";
    case Language::WfScript: return ".wfscript";
  }
  return "";
}

// Source format: .aicl and .aijs are the same
// AICL format under two extensions.
inline const char* format_name(Language language) {
  switch (language) {
    case Language::Aicl: return "aicl";
    case Language::Aijs: return "aicl";
    case Language::WfScript: return "wfscript";
  }
  return "unknown";
}

inline bool same_format(Language a, Language b) {
  return std::string(format_name(a)) == format_name(b);
}

// Builtins a script may ask for. Anything outside
// this list is refused: dangerous names by their
// own refusal, unknown names as unknown.
inline bool is_safe_builtin(const std::string& name) {
  static const char* const kSafe[] = {
      "log",        "print",      "clamp",
      "lerp",       "min",        "max",
      "abs",        "floor",      "ceil",
      "sqrt",       "sin",        "cos",
      "atan2",      "vec_length", "vec_normalize",
      "random_seeded", "time_seconds", "entity_position",
      "entity_rotation", "input_axis", "input_button",
      "play_sound", "spawn_particle", "set_animation",
  };
  for (const char* safe : kSafe)
    if (name == safe) return true;
  return false;
}

// Builtins that are refused by name as dangerous:
// code evaluation, process and FFI access, file
// and network I/O, environment reads and online
// AI calls.
inline bool is_dangerous_builtin(const std::string& name) {
  static const char* const kDangerous[] = {
      "eval",          "exec",        "compile",
      "system",        "process_spawn", "ffi_call",
      "file_read",     "file_write",  "file_delete",
      "network_fetch", "socket_open", "env_get",
      "aiapi",         "aiapi_online", "think_online",
      "load_library",  "memory_poke", "thread_spawn",
  };
  for (const char* dangerous : kDangerous)
    if (name == dangerous) return true;
  return false;
}

struct ScriptSettings {
  // Panel totals the enabled scripts must fit.
  std::uint64_t max_total_instructions = 20000000ull;
  std::uint64_t max_total_memory_bytes = 134217728ull;
  bool operator==(const ScriptSettings& o) const {
    return max_total_instructions ==
               o.max_total_instructions &&
           max_total_memory_bytes == o.max_total_memory_bytes;
  }
};

struct ScriptEntry {
  std::string id;
  // Project-relative source path, forward slashes.
  std::string path;
  Language language = Language::Aicl;
  std::string entry_point = "main";
  std::uint64_t instruction_budget = 100000ull;
  std::uint64_t memory_budget_bytes = 1048576ull;
  int timeout_ms = 100;
  bool enabled = true;
  // Asking to go online is refused by name:
  // a3_online_authorized=false, unconditionally.
  bool requests_online = false;
  std::vector<std::string> builtins;
  bool operator==(const ScriptEntry& o) const {
    return id == o.id && path == o.path &&
           language == o.language &&
           entry_point == o.entry_point &&
           instruction_budget == o.instruction_budget &&
           memory_budget_bytes == o.memory_budget_bytes &&
           timeout_ms == o.timeout_ms && enabled == o.enabled &&
           requests_online == o.requests_online &&
           builtins == o.builtins;
  }
};

struct ScriptVmPanel {
  ScriptSettings settings;
  std::vector<ScriptEntry> scripts;
  // Plain caliber: online access is not authorised
  // and no script is executed by this layer.
  bool a3_online_authorized = false;
  bool executed = false;
  const ScriptEntry* find_script(const std::string& id) const {
    for (const ScriptEntry& entry : scripts)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  bool operator==(const ScriptVmPanel& o) const {
    return settings == o.settings && scripts == o.scripts &&
           a3_online_authorized == o.a3_online_authorized &&
           executed == o.executed;
  }
};

namespace detail {
inline bool valid_id(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline bool valid_identifier(const std::string& name) {
  if (name.empty() || name.size() > kMaxIdLength) return false;
  const char first = name[0];
  const bool first_ok = (first >= 'a' && first <= 'z') ||
                        (first >= 'A' && first <= 'Z') ||
                        first == '_';
  if (!first_ok) return false;
  for (char c : name) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_';
    if (!ok) return false;
  }
  return true;
}
// Project-relative path: forward slashes, no
// leading slash, no drive colon, no backslash, no
// empty, "." or ".." segment.
inline bool valid_relative_path(const std::string& path) {
  if (path.empty() || path.size() > kMaxPathLength) return false;
  if (path.front() == '/' || path.back() == '/') return false;
  std::size_t start = 0;
  while (start < path.size()) {
    const std::size_t slash = path.find('/', start);
    const std::string segment =
        path.substr(start, slash == std::string::npos
                               ? std::string::npos
                               : slash - start);
    if (segment.empty() || segment == "." || segment == "..")
      return false;
    for (char c : segment) {
      const bool ok = (c >= 'a' && c <= 'z') ||
                      (c >= 'A' && c <= 'Z') ||
                      (c >= '0' && c <= '9') || c == '_' ||
                      c == '-' || c == '.';
      if (!ok) return false;
    }
    if (slash == std::string::npos) break;
    start = slash + 1;
  }
  return true;
}
inline bool has_extension(const std::string& path,
                          const char* extension) {
  const std::size_t len = std::string(extension).size();
  return path.size() > len &&
         path.compare(path.size() - len, len, extension) == 0;
}
}  // namespace detail

inline std::string validate_settings(
    const ScriptSettings& settings) {
  if (settings.max_total_instructions < 1 ||
      settings.max_total_instructions >
          kMaxTotalInstructionsCap)
    return "ScriptFieldOutOfRange:settings"
           ":max_total_instructions=" +
           std::to_string(settings.max_total_instructions) +
           ":range=1.." +
           std::to_string(kMaxTotalInstructionsCap);
  if (settings.max_total_memory_bytes < 1 ||
      settings.max_total_memory_bytes >
          kMaxTotalMemoryBytesCap)
    return "ScriptFieldOutOfRange:settings"
           ":max_total_memory_bytes=" +
           std::to_string(settings.max_total_memory_bytes) +
           ":range=1.." +
           std::to_string(kMaxTotalMemoryBytesCap);
  return "";
}

inline std::string validate_script(const ScriptEntry& script) {
  if (!detail::valid_id(script.id))
    return "ScriptIdInvalid:id=" + script.id;
  const std::string where = "id=" + script.id;
  if (!detail::valid_relative_path(script.path))
    return "ScriptPathInvalid:" + where +
           ":path=" + script.path +
           ":expected=project_relative_forward_slashes";
  const char* extension = language_extension(script.language);
  if (!detail::has_extension(script.path, extension))
    return "ScriptPathExtensionMismatch:" + where +
           ":path=" + script.path + ":language=" +
           language_name(script.language) +
           ":expected_extension=" + extension +
           ":format=" + format_name(script.language);
  if (!detail::valid_identifier(script.entry_point))
    return "ScriptEntryPointInvalid:" + where +
           ":entry_point=" + script.entry_point;
  if (is_dangerous_builtin(script.entry_point))
    return "ScriptEntryPointDangerous:" + where +
           ":entry_point=" + script.entry_point;
  if (script.instruction_budget < 1 ||
      script.instruction_budget > kMaxInstructionBudgetCap)
    return "ScriptFieldOutOfRange:" + where +
           ":instruction_budget=" +
           std::to_string(script.instruction_budget) +
           ":range=1.." +
           std::to_string(kMaxInstructionBudgetCap);
  if (script.memory_budget_bytes < 1 ||
      script.memory_budget_bytes > kMaxMemoryBudgetBytesCap)
    return "ScriptFieldOutOfRange:" + where +
           ":memory_budget_bytes=" +
           std::to_string(script.memory_budget_bytes) +
           ":range=1.." +
           std::to_string(kMaxMemoryBudgetBytesCap);
  if (script.timeout_ms < 1 ||
      script.timeout_ms > kMaxTimeoutMsCap)
    return "ScriptFieldOutOfRange:" + where + ":timeout_ms=" +
           std::to_string(script.timeout_ms) + ":range=1.." +
           std::to_string(kMaxTimeoutMsCap);
  if (script.requests_online)
    return "ScriptOnlineNotAuthorized:" + where +
           ":requests_online=true"
           ":a3_online_authorized=false";
  if (script.builtins.size() > kMaxBuiltinsPerScript)
    return "ScriptBuiltinCountInvalid:" + where + ":count=" +
           std::to_string(script.builtins.size()) + ":max=" +
           std::to_string(kMaxBuiltinsPerScript);
  for (std::size_t i = 0; i < script.builtins.size(); ++i) {
    const std::string& builtin = script.builtins[i];
    if (is_dangerous_builtin(builtin))
      return "ScriptDangerousBuiltin:" + where +
             ":builtin=" + builtin +
             ":a3_online_authorized=false";
    if (!is_safe_builtin(builtin))
      return "ScriptUnknownBuiltin:" + where +
             ":builtin=" + builtin +
             ":expected=allowlisted_builtin";
    for (std::size_t j = i + 1; j < script.builtins.size(); ++j)
      if (script.builtins[j] == builtin)
        return "ScriptBuiltinDuplicate:" + where +
               ":builtin=" + builtin;
  }
  return "";
}

inline std::uint64_t enabled_instructions(
    const ScriptVmPanel& panel) {
  std::uint64_t total = 0;
  for (const ScriptEntry& script : panel.scripts)
    if (script.enabled) total += script.instruction_budget;
  return total;
}

inline std::uint64_t enabled_memory_bytes(
    const ScriptVmPanel& panel) {
  std::uint64_t total = 0;
  for (const ScriptEntry& script : panel.scripts)
    if (script.enabled) total += script.memory_budget_bytes;
  return total;
}

// Whole-panel validation: caliber fields, settings,
// every script, duplicate ids, duplicate
// path-plus-entry pairs and the enabled panel
// budget totals.
inline std::string validate_panel(const ScriptVmPanel& panel) {
  if (panel.a3_online_authorized)
    return "ScriptA3OnlineAuthorizedInDataLayer"
           ":a3_online_authorized=true:expected=false";
  if (panel.executed)
    return "ScriptExecutedInDataLayer:executed=true"
           ":expected=false";
  std::string err = validate_settings(panel.settings);
  if (!err.empty()) return err;
  if (panel.scripts.size() > kMaxScripts)
    return "ScriptCountInvalid:count=" +
           std::to_string(panel.scripts.size()) + ":max=" +
           std::to_string(kMaxScripts);
  for (std::size_t i = 0; i < panel.scripts.size(); ++i) {
    err = validate_script(panel.scripts[i]);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.scripts.size(); ++j) {
      if (panel.scripts[j].id == panel.scripts[i].id)
        return "ScriptIdDuplicate:id=" + panel.scripts[i].id;
      if (panel.scripts[j].path == panel.scripts[i].path &&
          panel.scripts[j].entry_point ==
              panel.scripts[i].entry_point)
        return "ScriptPathEntryDuplicate:id=" +
               panel.scripts[i].id + ":other_id=" +
               panel.scripts[j].id + ":path=" +
               panel.scripts[i].path + ":entry_point=" +
               panel.scripts[i].entry_point;
    }
  }
  const std::uint64_t instructions = enabled_instructions(panel);
  if (instructions > panel.settings.max_total_instructions)
    return "ScriptTotalInstructionBudgetExceeded"
           ":enabled_instructions=" +
           std::to_string(instructions) +
           ":max_total_instructions=" +
           std::to_string(panel.settings.max_total_instructions);
  const std::uint64_t memory = enabled_memory_bytes(panel);
  if (memory > panel.settings.max_total_memory_bytes)
    return "ScriptTotalMemoryBudgetExceeded"
           ":enabled_memory_bytes=" + std::to_string(memory) +
           ":max_total_memory_bytes=" +
           std::to_string(panel.settings.max_total_memory_bytes);
  return "";
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string set_settings(ScriptVmPanel* panel,
                                const ScriptSettings& s) {
  ScriptVmPanel next = *panel;
  next.settings = s;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_script(ScriptVmPanel* panel,
                              const ScriptEntry& script) {
  ScriptVmPanel next = *panel;
  next.scripts.push_back(script);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_script(ScriptVmPanel* panel,
                                 const ScriptEntry& script) {
  ScriptVmPanel next = *panel;
  bool found = false;
  for (ScriptEntry& entry : next.scripts)
    if (entry.id == script.id) {
      entry = script;
      found = true;
    }
  if (!found) return "ScriptUnknown:id=" + script.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_script(ScriptVmPanel* panel,
                                 const std::string& id) {
  if (panel->find_script(id) == nullptr)
    return "ScriptUnknown:id=" + id;
  ScriptVmPanel next = *panel;
  std::vector<ScriptEntry> kept;
  for (const ScriptEntry& entry : next.scripts)
    if (entry.id != id) kept.push_back(entry);
  next.scripts = kept;
  *panel = next;
  return "";
}

struct ScriptVmReport {
  std::string error;
  std::size_t script_count = 0;
  std::size_t enabled_count = 0;
  std::size_t aicl_format_count = 0;
  std::size_t wfscript_format_count = 0;
  std::uint64_t enabled_instruction_budget = 0;
  std::uint64_t enabled_memory_budget_bytes = 0;
  int max_timeout_ms = 0;
  // Report only: nothing is executed and online
  // access stays unauthorised.
  bool a3_online_authorized = false;
  bool executed = false;
  bool ok() const { return error.empty(); }
};

inline ScriptVmReport report_scriptvm(
    const ScriptVmPanel& panel) {
  ScriptVmReport report;
  report.error = validate_panel(panel);
  if (!report.error.empty()) return report;
  report.script_count = panel.scripts.size();
  report.enabled_instruction_budget =
      enabled_instructions(panel);
  report.enabled_memory_budget_bytes =
      enabled_memory_bytes(panel);
  for (const ScriptEntry& script : panel.scripts) {
    if (script.enabled) ++report.enabled_count;
    // .aicl and .aijs count as the one AICL format.
    if (std::string(format_name(script.language)) == "aicl")
      ++report.aicl_format_count;
    else
      ++report.wfscript_format_count;
    if (script.timeout_ms > report.max_timeout_ms)
      report.max_timeout_ms = script.timeout_ms;
  }
  return report;
}

// Executing a script is outside the data layer
// and is refused by name.
inline std::string execute(const ScriptVmPanel& panel,
                           const std::string& id) {
  if (panel.find_script(id) == nullptr)
    return "ScriptUnknown:id=" + id;
  return "ScriptExecuteRefused:id=" + id +
         ":executed=" +
         std::string(panel.executed ? "true" : "false") +
         ":a3_online_authorized=false"
         ":real_script_execution=NOT_VERIFIED";
}
inline std::string execute(const ScriptVmPanel& panel) {
  return "ScriptExecuteRefused:executed=" +
         std::string(panel.executed ? "true" : "false") +
         ":scripts=" + std::to_string(panel.scripts.size()) +
         ":a3_online_authorized=false"
         ":real_script_execution=NOT_VERIFIED";
}

// Online access is refused unconditionally in this
// layer: a3_online_authorized=false, whatever the
// script or the panel claims.
inline std::string request_online(const ScriptVmPanel& panel,
                                  const std::string& id) {
  if (panel.find_script(id) == nullptr)
    return "ScriptUnknown:id=" + id;
  return "ScriptOnlineRefused:id=" + id +
         ":a3_online_authorized=false"
         ":executed=false"
         ":online=NOT_VERIFIED";
}

inline std::string describe_panel(const ScriptVmPanel& panel) {
  std::size_t enabled = 0, aicl_format = 0;
  for (const ScriptEntry& script : panel.scripts) {
    if (script.enabled) ++enabled;
    if (std::string(format_name(script.language)) == "aicl")
      ++aicl_format;
  }
  return "ScriptVmPanel scripts=" +
         std::to_string(panel.scripts.size()) +
         " enabled=" + std::to_string(enabled) +
         " aicl_format=" + std::to_string(aicl_format) +
         " a3_online_authorized=false"
         " executed=false"
         " real_window=NOT_VERIFIED"
         " real_script_execution=NOT_VERIFIED";
}

// ---- Deterministic serialization -------------------
// Line format, fields in fixed order, strings
// percent-escaped (empty string is "~", a literal
// '~' escapes to %7E), floats with %.9g so a float
// round-trips exactly. Same panel always serializes
// to the same bytes; deserialize is strict about
// structure and transactional on the target panel.

namespace detail {
inline std::string escape(const std::string& value) {
  if (value.empty()) return "~";
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (unsigned char c : value) {
    const bool plain = (c >= 'a' && c <= 'z') ||
                       (c >= 'A' && c <= 'Z') ||
                       (c >= '0' && c <= '9') || c == '_' ||
                       c == '-' || c == '.';
    if (plain) {
      out += static_cast<char>(c);
    } else {
      out += '%';
      out += hex[c >> 4];
      out += hex[c & 0x0f];
    }
  }
  return out;
}
inline bool unescape(const std::string& value,
                     std::string* out) {
  if (value == "~") {
    *out = "";
    return true;
  }
  std::string result;
  for (std::size_t i = 0; i < value.size(); ++i) {
    if (value[i] != '%') {
      result += value[i];
      continue;
    }
    if (i + 2 >= value.size()) return false;
    const auto digit = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      return -1;
    };
    const int hi = digit(value[i + 1]);
    const int lo = digit(value[i + 2]);
    if (hi < 0 || lo < 0) return false;
    result += static_cast<char>(hi * 16 + lo);
    i += 2;
  }
  *out = result;
  return true;
}
inline std::vector<std::string> split_lines(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t start = 0;
  while (start < text.size()) {
    const std::size_t end = text.find('\n', start);
    if (end == std::string::npos) {
      lines.push_back(text.substr(start));
      break;
    }
    lines.push_back(text.substr(start, end - start));
    start = end + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t start = 0;
  while (start <= line.size()) {
    const std::size_t end = line.find(' ', start);
    if (end == std::string::npos) {
      fields.push_back(line.substr(start));
      break;
    }
    fields.push_back(line.substr(start, end - start));
    start = end + 1;
  }
  return fields;
}
inline bool field_value(const std::vector<std::string>& fields,
                        std::size_t index, const char* key,
                        std::string* value) {
  if (index >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[index].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[index].substr(prefix.size());
  return true;
}
inline bool parse_u64(const std::string& text,
                      std::uint64_t* value) {
  if (text.empty() || text.size() > 18) return false;
  std::uint64_t result = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    result = result * 10 + static_cast<std::uint64_t>(c - '0');
  }
  *value = result;
  return true;
}
inline bool parse_i64(const std::string& text,
                      std::int64_t* value) {
  if (text.empty()) return false;
  const bool negative = text[0] == '-';
  std::uint64_t magnitude = 0;
  if (!parse_u64(text.substr(negative ? 1 : 0), &magnitude) ||
      magnitude > 0x7fffffffffffffffull)
    return false;
  *value = negative ? -static_cast<std::int64_t>(magnitude)
                    : static_cast<std::int64_t>(magnitude);
  return true;
}
inline bool parse_f32(const std::string& text, float* value) {
  if (text.empty()) return false;
  errno = 0;
  char* end = nullptr;
  const float parsed = std::strtof(text.c_str(), &end);
  if (errno != 0 || end == text.c_str() ||
      *end != '\0' || !std::isfinite(parsed))
    return false;
  *value = parsed;
  return true;
}
inline std::string fmt_f32(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%.9g",
                static_cast<double>(value == 0.0f ? 0.0f
                                                   : value));
  return buf;
}
inline bool parse_bool(const std::string& text, bool* value) {
  if (text == "0") { *value = false; return true; }
  if (text == "1") { *value = true; return true; }
  return false;
}
inline const char* bool_text(bool value) {
  return value ? "1" : "0";
}
}  // namespace detail

namespace detail {
inline bool language_from(const std::string& name,
                          Language* language) {
  if (name == "aicl") *language = Language::Aicl;
  else if (name == "aijs") *language = Language::Aijs;
  else if (name == "wfscript") *language = Language::WfScript;
  else return false;
  return true;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool a3_online_authorized = false;
  bool executed = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_panel(
    const ScriptVmPanel& panel) {
  SerializeResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  const ScriptSettings& s = panel.settings;
  std::string& out = result.text;
  out += "scriptvm67-panel v1\n";
  out += "a3_online_authorized=false\n";
  out += "executed=false\n";
  out += "settings max_total_instructions=" +
         std::to_string(s.max_total_instructions) +
         " max_total_memory_bytes=" +
         std::to_string(s.max_total_memory_bytes) + "\n";
  out += "scripts=" + std::to_string(panel.scripts.size()) +
         "\n";
  for (const ScriptEntry& script : panel.scripts) {
    out += "script id=" + detail::escape(script.id) +
           " path=" + detail::escape(script.path) +
           " language=" + language_name(script.language) +
           " format=" + format_name(script.language) +
           " entry=" + detail::escape(script.entry_point) +
           " instruction_budget=" +
           std::to_string(script.instruction_budget) +
           " memory_budget_bytes=" +
           std::to_string(script.memory_budget_bytes) +
           " timeout_ms=" + std::to_string(script.timeout_ms) +
           " enabled=" + detail::bool_text(script.enabled) +
           " requests_online=" +
           detail::bool_text(script.requests_online) +
           " builtins=" +
           std::to_string(script.builtins.size()) + "\n";
    for (const std::string& builtin : script.builtins)
      out += "builtin name=" + detail::escape(builtin) + "\n";
  }
  return result;
}

// Strict, transactional parse: on any refusal the
// target panel is left untouched. The format field
// must agree with the language, so a .aijs entry
// can never be relabelled as another format.
inline std::string deserialize_panel(const std::string& text,
                                     ScriptVmPanel* panel) {
  const std::vector<std::string> lines =
      detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string("ScriptDeserializeInvalid:line=") +
           std::to_string(cursor + 1) + ":reason=" + reason;
  };
  const auto next_fields =
      [&lines, &cursor](const char* tag,
                        std::size_t field_count,
                        std::vector<std::string>* fields) {
        if (cursor >= lines.size()) return false;
        *fields = detail::split_fields(lines[cursor]);
        if (fields->size() != field_count + 1 ||
            (*fields)[0] != tag)
          return false;
        ++cursor;
        return true;
      };
  const auto count_line =
      [&lines, &cursor](const char* key, std::size_t cap,
                        std::uint64_t* count) {
        const std::string prefix = std::string(key) + "=";
        if (cursor >= lines.size() ||
            lines[cursor].compare(0, prefix.size(), prefix) !=
                0 ||
            !detail::parse_u64(
                lines[cursor].substr(prefix.size()), count) ||
            *count > cap)
          return false;
        ++cursor;
        return true;
      };
  if (lines.size() < 3 || lines[0] != "scriptvm67-panel v1")
    return "ScriptDeserializeInvalid:line=1:reason=header";
  if (lines[1] != "a3_online_authorized=false")
    return "ScriptDeserializeInvalid:line=2:reason="
           "a3_online_authorized_not_false";
  if (lines[2] != "executed=false")
    return "ScriptDeserializeInvalid:line=3:reason="
           "executed_not_false";
  cursor = 3;
  ScriptVmPanel next;
  std::vector<std::string> fields;
  std::string value;
  std::uint64_t count = 0;
  {
    ScriptSettings& s = next.settings;
    if (!next_fields("settings", 2, &fields) ||
        !detail::field_value(fields, 1, "max_total_instructions",
                             &value) ||
        !detail::parse_u64(value, &s.max_total_instructions) ||
        !detail::field_value(fields, 2, "max_total_memory_bytes",
                             &value) ||
        !detail::parse_u64(value, &s.max_total_memory_bytes))
      return fail("settings_line");
  }
  if (!count_line("scripts", kMaxScripts, &count))
    return fail("scripts_count");
  for (std::uint64_t i = 0; i < count; ++i) {
    ScriptEntry script;
    std::string format;
    std::uint64_t builtins = 0;
    std::int64_t timeout = 0;
    if (!next_fields("script", 11, &fields) ||
        !detail::field_value(fields, 1, "id", &value) ||
        !detail::unescape(value, &script.id) ||
        !detail::field_value(fields, 2, "path", &value) ||
        !detail::unescape(value, &script.path) ||
        !detail::field_value(fields, 3, "language", &value) ||
        !detail::language_from(value, &script.language) ||
        !detail::field_value(fields, 4, "format", &format) ||
        format != format_name(script.language) ||
        !detail::field_value(fields, 5, "entry", &value) ||
        !detail::unescape(value, &script.entry_point) ||
        !detail::field_value(fields, 6, "instruction_budget",
                             &value) ||
        !detail::parse_u64(value, &script.instruction_budget) ||
        !detail::field_value(fields, 7, "memory_budget_bytes",
                             &value) ||
        !detail::parse_u64(value, &script.memory_budget_bytes) ||
        !detail::field_value(fields, 8, "timeout_ms", &value) ||
        !detail::parse_i64(value, &timeout) ||
        timeout < -2147483648ll || timeout > 2147483647ll ||
        !detail::field_value(fields, 9, "enabled", &value) ||
        !detail::parse_bool(value, &script.enabled) ||
        !detail::field_value(fields, 10, "requests_online",
                             &value) ||
        !detail::parse_bool(value, &script.requests_online) ||
        !detail::field_value(fields, 11, "builtins", &value) ||
        !detail::parse_u64(value, &builtins) ||
        builtins > kMaxBuiltinsPerScript)
      return fail("script_line");
    script.timeout_ms = static_cast<int>(timeout);
    for (std::uint64_t j = 0; j < builtins; ++j) {
      std::string builtin;
      if (!next_fields("builtin", 1, &fields) ||
          !detail::field_value(fields, 1, "name", &value) ||
          !detail::unescape(value, &builtin))
        return fail("builtin_line");
      script.builtins.push_back(builtin);
    }
    next.scripts.push_back(script);
  }
  if (cursor != lines.size()) return fail("trailing_lines");
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

}  // namespace wf::editor::scriptvm67
