#include "weftforge/core/config.h"

#include <algorithm>
#include <cctype>
#include <sstream>

#include "weftforge/core/filesystem.h"

namespace wf {
namespace {

std::string trim(std::string_view text) {
  std::size_t begin = 0;
  std::size_t end = text.size();
  while (begin < end && std::isspace(static_cast<unsigned char>(text[begin]))) {
    ++begin;
  }
  while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1]))) {
    --end;
  }
  return std::string(text.substr(begin, end - begin));
}

}  // namespace

Result<Config> Config::load_from_file(const std::string& path) {
  auto text = fs::read_text_file(path);
  if (!text) {
    return text.error();
  }
  return parse(text.value());
}

Result<Config> Config::parse(std::string_view text) {
  Config config;
  std::string section;
  std::istringstream input{std::string(text)};
  std::string line;
  int line_number = 0;
  while (std::getline(input, line)) {
    ++line_number;
    const std::string trimmed = trim(line);
    if (trimmed.empty() || trimmed[0] == '#') {
      continue;
    }
    if (trimmed[0] == '[') {
      if (trimmed.back() != ']') {
        return make_error(ErrorCode::ParseError,
                          "malformed section header at line " + std::to_string(line_number));
      }
      section = trim(std::string_view(trimmed).substr(1, trimmed.size() - 2));
      if (section.empty()) {
        return make_error(ErrorCode::ParseError,
                          "empty section name at line " + std::to_string(line_number));
      }
      continue;
    }
    const std::size_t eq = trimmed.find('=');
    if (eq == std::string::npos) {
      return make_error(ErrorCode::ParseError,
                        "expected key = value at line " + std::to_string(line_number));
    }
    const std::string key = trim(std::string_view(trimmed).substr(0, eq));
    const std::string value = trim(std::string_view(trimmed).substr(eq + 1));
    if (key.empty()) {
      return make_error(ErrorCode::ParseError,
                        "empty key at line " + std::to_string(line_number));
    }
    const std::string full_key = section.empty() ? key : section + "." + key;
    config.values_[full_key] = value;
  }
  return config;
}

bool Config::has(const std::string& key) const {
  return values_.find(key) != values_.end();
}

std::string Config::get_string(const std::string& key, const std::string& fallback) const {
  const auto it = values_.find(key);
  return it == values_.end() ? fallback : it->second;
}

Result<std::string> Config::require_string(const std::string& key) const {
  const auto it = values_.find(key);
  if (it == values_.end()) {
    return make_error(ErrorCode::NotFound, "missing config key: " + key);
  }
  return it->second;
}

double Config::get_double(const std::string& key, double fallback) const {
  const auto it = values_.find(key);
  if (it == values_.end()) {
    return fallback;
  }
  try {
    std::size_t consumed = 0;
    const double value = std::stod(it->second, &consumed);
    return consumed == it->second.size() ? value : fallback;
  } catch (...) {
    return fallback;
  }
}

std::int64_t Config::get_int(const std::string& key, std::int64_t fallback) const {
  const auto it = values_.find(key);
  if (it == values_.end()) {
    return fallback;
  }
  try {
    std::size_t consumed = 0;
    const long long value = std::stoll(it->second, &consumed);
    return consumed == it->second.size() ? static_cast<std::int64_t>(value) : fallback;
  } catch (...) {
    return fallback;
  }
}

bool Config::get_bool(const std::string& key, bool fallback) const {
  const auto it = values_.find(key);
  if (it == values_.end()) {
    return fallback;
  }
  std::string lowered = it->second;
  std::transform(lowered.begin(), lowered.end(), lowered.begin(),
                 [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  if (lowered == "true" || lowered == "1" || lowered == "yes" || lowered == "on") {
    return true;
  }
  if (lowered == "false" || lowered == "0" || lowered == "no" || lowered == "off") {
    return false;
  }
  return fallback;
}

void Config::set(const std::string& key, const std::string& value) {
  values_[key] = value;
}

std::string Config::serialize() const {
  // Section-preserving output: dotted keys are grouped under [section]
  // headers (first dot splits section from key), so a parse->serialize->
  // parse round trip keeps both values and section structure. Keys without
  // a dot are written first, without a header.
  std::ostringstream out;
  std::string current_section;
  bool first_section = true;
  for (const auto& [key, value] : values_) {
    const std::size_t dot = key.find('.');
    const std::string section = dot == std::string::npos ? "" : key.substr(0, dot);
    const std::string short_key = dot == std::string::npos ? key : key.substr(dot + 1);
    if (section != current_section) {
      if (!first_section) {
        out << '\n';
      }
      first_section = false;
      current_section = section;
      if (!section.empty()) {
        out << '[' << section << "]\n";
      }
    }
    out << short_key << " = " << value << '\n';
  }
  return out.str();
}

}  // namespace wf
