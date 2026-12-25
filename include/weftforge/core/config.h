#pragma once

// WEFTFORGE core: configuration files.
//
// Format: `key = value` lines, `#` comments, `[section]` headers producing
// `section.key` names. Values are stored as strings and read through typed
// getters with explicit fallbacks, so a missing or malformed value can never
// silently become a wrong default deep inside the engine.

#include <cstdint>
#include <map>
#include <string>
#include <string_view>

#include "weftforge/core/result.h"

namespace wf {

class Config {
 public:
  static Result<Config> load_from_file(const std::string& path);
  static Result<Config> parse(std::string_view text);

  bool has(const std::string& key) const;
  std::size_t size() const { return values_.size(); }

  std::string get_string(const std::string& key, const std::string& fallback) const;
  Result<std::string> require_string(const std::string& key) const;
  double get_double(const std::string& key, double fallback) const;
  std::int64_t get_int(const std::string& key, std::int64_t fallback) const;
  bool get_bool(const std::string& key, bool fallback) const;

  void set(const std::string& key, const std::string& value);
  std::string serialize() const;

 private:
  std::map<std::string, std::string> values_;
};

}  // namespace wf
