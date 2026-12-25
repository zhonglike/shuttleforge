// Shuttleforge AICL editor console data layer (2026-12-25,
// eighth cut). No GUI: this is the model a future editor
// panel renders -- a registry of AICL scripts, each owned
// by an A2 AiclHotReloader, with per-script rows (version,
// last reload outcome by name, named error, content hash,
// log tail) and aggregate counts. Polling is explicit
// (poll_all / poll_one); there is no OS file watcher and
// no background thread, stated plainly. Errors are named
// strings, never silent: duplicate registration, unknown
// script, and every reload outcome surface in the row.
// Online ASK/THINK stays governed by each reloader's
// AiPolicy (default offline); the console cannot widen it
// (A3 online channel still needs owner authorization).
#pragma once

#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "weftforge/framework/aicl_hot_reload.h"

namespace wf::aicl_host {

struct AiclConsoleRow {
  std::string name;         // registry name (unique)
  std::string script_path;
  bool has_active = false;  // a version loaded successfully
  std::uint64_t version = 0;
  std::string outcome;      // reload_outcome_name of last poll
  std::string message;      // named outcome + detail
  std::string content_hash_hex;
  std::size_t unrestored_entities = 0;
  std::vector<std::string> log_tail;  // last N ENGINE_LOG lines
  bool healthy() const {
    return has_active &&
           (outcome == "AICL_HOT_RELOAD_OK" ||
            outcome == "AICL_HOT_RELOAD_NO_CHANGE" ||
            outcome.empty());
  }
};

struct AiclConsoleSummary {
  std::size_t scripts = 0;
  std::size_t active = 0;
  std::size_t healthy = 0;
  std::size_t rolled_back = 0;
  std::size_t load_failed = 0;
  std::size_t missing = 0;
};

inline std::string aicl_hash_hex(std::uint64_t h) {
  char buf[17];
  std::snprintf(buf, sizeof(buf), "%016llx",
                static_cast<unsigned long long>(h));
  return buf;
}

class AiclConsoleModel {
 public:
  static constexpr std::size_t kLogTailLines = 8;

  // Register a script under a unique name. The reloader
  // is created here (real vendored runtime by default;
  // factory injectable for tests, same seam as A2).
  std::string add_script(
      const std::string& name, const std::string& script_path,
      HotReloadConfig config = {},
      AiclHotReloader::InterpreterFactory factory = nullptr) {
    if (name.empty()) return "AICL_CONSOLE_NAME_EMPTY";
    if (script_path.empty()) return "AICL_CONSOLE_PATH_EMPTY";
    if (find(name) != nullptr)
      return "AICL_CONSOLE_DUPLICATE_SCRIPT:" + name;
    Entry e;
    e.name = name;
    e.reloader = std::make_unique<AiclHotReloader>(
        script_path, config, std::move(factory));
    entries_.push_back(std::move(e));
    return "";
  }
  std::string remove_script(const std::string& name) {
    for (auto it = entries_.begin(); it != entries_.end(); ++it)
      if (it->name == name) {
        entries_.erase(it);
        return "";
      }
    return "AICL_CONSOLE_UNKNOWN_SCRIPT:" + name;
  }
  bool has_script(const std::string& name) const {
    return find(name) != nullptr;
  }
  std::size_t size() const { return entries_.size(); }

  // Poll one script (hash-detect + candidate reload via
  // A2). Unknown name is a named refusal row.
  AiclConsoleRow poll_one(const std::string& name) {
    Entry* e = find(name);
    if (e == nullptr) {
      AiclConsoleRow row;
      row.name = name;
      row.outcome = "AICL_CONSOLE_UNKNOWN_SCRIPT";
      row.message = "AICL_CONSOLE_UNKNOWN_SCRIPT:" + name;
      return row;
    }
    e->last = e->reloader->poll();
    e->polled = true;
    return row_of(*e);
  }
  std::vector<AiclConsoleRow> poll_all() {
    std::vector<AiclConsoleRow> rows;
    for (Entry& e : entries_) {
      e.last = e.reloader->poll();
      e.polled = true;
      rows.push_back(row_of(e));
    }
    return rows;
  }
  // Current rows without polling (panel refresh).
  std::vector<AiclConsoleRow> rows() const {
    std::vector<AiclConsoleRow> out;
    for (const Entry& e : entries_) out.push_back(row_of(e));
    return out;
  }
  AiclConsoleSummary summary() const {
    AiclConsoleSummary s;
    s.scripts = entries_.size();
    for (const Entry& e : entries_) {
      AiclConsoleRow row = row_of(e);
      if (row.has_active) ++s.active;
      if (row.healthy()) ++s.healthy;
      if (row.outcome == "AICL_HOT_RELOAD_ROLLED_BACK")
        ++s.rolled_back;
      if (row.outcome == "AICL_HOT_RELOAD_LOAD_FAILED")
        ++s.load_failed;
      if (row.outcome == "AICL_HOT_RELOAD_FILE_MISSING")
        ++s.missing;
    }
    return s;
  }
  // Escape hatch for the editor/tests: the live reloader
  // (world/host access). Nullptr for unknown names.
  AiclHotReloader* reloader(const std::string& name) {
    Entry* e = find(name);
    return e == nullptr ? nullptr : e->reloader.get();
  }

 private:
  struct Entry {
    std::string name;
    std::unique_ptr<AiclHotReloader> reloader;
    ReloadResult last{};
    bool polled = false;
  };
  Entry* find(const std::string& name) {
    for (Entry& e : entries_)
      if (e.name == name) return &e;
    return nullptr;
  }
  const Entry* find(const std::string& name) const {
    for (const Entry& e : entries_)
      if (e.name == name) return &e;
    return nullptr;
  }
  AiclConsoleRow row_of(const Entry& e) const {
    AiclConsoleRow row;
    row.name = e.name;
    row.script_path = e.reloader->script_path();
    row.has_active = e.reloader->has_active();
    row.version = e.reloader->version();
    if (e.polled) {
      row.outcome = reload_outcome_name(e.last.outcome);
      row.message = e.last.message;
      row.content_hash_hex = aicl_hash_hex(e.last.content_hash);
      row.unrestored_entities = e.last.unrestored_entities;
    }
    // log_lines() harvests (mutates the reloader's pending
    // buffer); the console owns the reloader, so const_cast
    // here is contained and documented.
    const std::vector<std::string>& log =
        const_cast<AiclHotReloader&>(*e.reloader).log_lines();
    const std::size_t begin =
        log.size() > kLogTailLines ? log.size() - kLogTailLines
                                   : 0;
    row.log_tail.assign(log.begin() +
                            static_cast<std::ptrdiff_t>(begin),
                        log.end());
    return row;
  }
  std::vector<Entry> entries_;
};

}  // namespace wf::aicl_host
