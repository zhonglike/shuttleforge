#include "weftforge/core/plugin.h"

#include <algorithm>
#include <cctype>
#include <sstream>

#include "weftforge/core/log.h"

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

Result<PluginVersion> parse_plugin_version(const std::string& text) {
  std::vector<std::uint32_t> parts;
  std::istringstream input(text);
  std::string part;
  while (std::getline(input, part, '.')) {
    if (part.empty()) {
      return make_error(ErrorCode::ParseError, "malformed version: " + text);
    }
    for (char c : part) {
      if (!std::isdigit(static_cast<unsigned char>(c))) {
        return make_error(ErrorCode::ParseError, "malformed version: " + text);
      }
    }
    parts.push_back(static_cast<std::uint32_t>(std::stoul(part)));
  }
  if (parts.empty() || parts.size() > 3) {
    return make_error(ErrorCode::ParseError, "malformed version: " + text);
  }
  PluginVersion version;
  version.major = parts[0];
  version.minor = parts.size() > 1 ? parts[1] : 0;
  version.patch = parts.size() > 2 ? parts[2] : 0;
  return version;
}

int compare_versions(const PluginVersion& a, const PluginVersion& b) {
  if (a.major != b.major) {
    return a.major < b.major ? -1 : 1;
  }
  if (a.minor != b.minor) {
    return a.minor < b.minor ? -1 : 1;
  }
  if (a.patch != b.patch) {
    return a.patch < b.patch ? -1 : 1;
  }
  return 0;
}

std::string to_string(const PluginVersion& version) {
  return std::to_string(version.major) + "." + std::to_string(version.minor) + "." +
         std::to_string(version.patch);
}

Result<PluginManifest> parse_plugin_manifest(const std::string& text) {
  PluginManifest manifest;
  bool have_name = false;
  bool have_version = false;
  bool have_api = false;
  std::istringstream input(text);
  std::string line;
  int line_number = 0;
  while (std::getline(input, line)) {
    ++line_number;
    const std::string trimmed = trim(line);
    if (trimmed.empty() || trimmed[0] == '#') {
      continue;
    }
    const std::size_t eq = trimmed.find('=');
    if (eq == std::string::npos) {
      return make_error(ErrorCode::ParseError,
                        "manifest line " + std::to_string(line_number) + ": expected key = value");
    }
    const std::string key = trim(std::string_view(trimmed).substr(0, eq));
    const std::string value = trim(std::string_view(trimmed).substr(eq + 1));
    if (key == "name") {
      manifest.name = value;
      have_name = !value.empty();
    } else if (key == "version") {
      auto version = parse_plugin_version(value);
      if (!version) {
        return version.error();
      }
      manifest.version = version.value();
      have_version = true;
    } else if (key == "api_version") {
      try {
        manifest.api_version = static_cast<std::uint32_t>(std::stoul(value));
      } catch (...) {
        return make_error(ErrorCode::ParseError, "manifest api_version not a number");
      }
      have_api = true;
    } else if (key == "description") {
      manifest.description = value;
    } else if (key == "depends") {
      const std::size_t ge = value.find(">=");
      if (ge == std::string::npos) {
        return make_error(ErrorCode::ParseError,
                          "depends must look like name>=x.y.z at line " +
                              std::to_string(line_number));
      }
      PluginDependency dep;
      dep.name = trim(std::string_view(value).substr(0, ge));
      auto min_version = parse_plugin_version(trim(std::string_view(value).substr(ge + 2)));
      if (!min_version) {
        return min_version.error();
      }
      dep.min_version = min_version.value();
      manifest.dependencies.push_back(dep);
    } else {
      return make_error(ErrorCode::ParseError,
                        "unknown manifest key '" + key + "' at line " +
                            std::to_string(line_number));
    }
  }
  if (!have_name || !have_version || !have_api) {
    return make_error(ErrorCode::ParseError, "manifest requires name, version and api_version");
  }
  return manifest;
}

void PluginContext::log_info(const std::string& message) const {
  WF_LOG_INFO("plugin." + plugin_name_, message);
}

void PluginContext::log_error(const std::string& message) const {
  WF_LOG_ERROR("plugin." + plugin_name_, message);
}

Status PluginRegistry::register_plugin(PluginManifest manifest, InitFn init,
                                       ShutdownFn shutdown) {
  if (manifest.name.empty()) {
    return make_error(ErrorCode::InvalidArgument, "plugin name must not be empty");
  }
  if (plugins_.find(manifest.name) != plugins_.end()) {
    return make_error(ErrorCode::AlreadyExists, "plugin already registered: " + manifest.name);
  }
  Entry entry;
  const std::string name = manifest.name;
  entry.manifest = std::move(manifest);
  entry.init = std::move(init);
  entry.shutdown = std::move(shutdown);
  plugins_.emplace(name, std::move(entry));
  return ok_status();
}

Status PluginRegistry::load_all(EventBus& events, const Config& config) {
  // Topological order with cycle detection.
  std::vector<std::string> order;
  std::map<std::string, int> marks;  // 0=unvisited 1=visiting 2=done
  std::function<bool(const std::string&)> visit = [&](const std::string& name) -> bool {
    const auto it = plugins_.find(name);
    if (it == plugins_.end()) {
      return false;
    }
    if (marks[name] == 2) {
      return true;
    }
    if (marks[name] == 1) {
      it->second.state = PluginState::Rejected;
      it->second.detail = "dependency cycle";
      return false;
    }
    marks[name] = 1;
    bool ok = true;
    for (const auto& dep : it->second.manifest.dependencies) {
      if (plugins_.find(dep.name) == plugins_.end()) {
        it->second.state = PluginState::Rejected;
        it->second.detail = "missing dependency: " + dep.name;
        ok = false;
        continue;
      }
      if (!visit(dep.name)) {
        ok = false;
      }
    }
    marks[name] = 2;
    order.push_back(name);  // always processed; Rejected entries are skipped
    return ok;
  };
  for (const auto& [name, entry] : plugins_) {
    (void)entry;
    visit(name);
  }

  for (const std::string& name : order) {
    Entry& entry = plugins_.at(name);
    if (entry.state == PluginState::Rejected) {
      continue;
    }
    if (entry.manifest.api_version != kPluginApiVersion) {
      entry.state = PluginState::Rejected;
      entry.detail = "incompatible plugin API version " +
                     std::to_string(entry.manifest.api_version) + " (engine " +
                     std::to_string(kPluginApiVersion) + ")";
      continue;
    }
    bool deps_ok = true;
    std::string dep_detail;
    for (const auto& dep : entry.manifest.dependencies) {
      const auto dep_it = plugins_.find(dep.name);
      if (dep_it == plugins_.end()) {
        deps_ok = false;
        dep_detail = "missing dependency: " + dep.name;
        break;
      }
      if (dep_it->second.state != PluginState::Loaded) {
        deps_ok = false;
        dep_detail = "dependency not loaded: " + dep.name;
        break;
      }
      if (compare_versions(dep_it->second.manifest.version, dep.min_version) < 0) {
        deps_ok = false;
        dep_detail = "dependency " + dep.name + " version " +
                     to_string(dep_it->second.manifest.version) + " < required " +
                     to_string(dep.min_version);
        break;
      }
    }
    if (!deps_ok) {
      entry.state = PluginState::Rejected;
      entry.detail = dep_detail;
      continue;
    }
    PluginContext context(events, config, name);
    try {
      Status status = entry.init ? entry.init(context) : ok_status();
      if (!status) {
        entry.state = PluginState::Failed;
        entry.detail = status.error().message;
        continue;
      }
    } catch (const std::exception& ex) {
      entry.state = PluginState::Failed;
      entry.detail = std::string("exception during init: ") + ex.what();
      continue;
    } catch (...) {
      entry.state = PluginState::Failed;
      entry.detail = "unknown exception during init";
      continue;
    }
    entry.state = PluginState::Loaded;
    entry.detail = "loaded";
    load_order_.push_back(name);
  }
  return ok_status();
}

void PluginRegistry::unload_all() {
  for (auto it = load_order_.rbegin(); it != load_order_.rend(); ++it) {
    Entry& entry = plugins_.at(*it);
    if (entry.shutdown) {
      try {
        entry.shutdown();
      } catch (...) {
        // A faulty shutdown must not break engine teardown.
      }
    }
    entry.state = PluginState::Registered;
    entry.detail = "unloaded";
  }
  load_order_.clear();
}

bool PluginRegistry::is_loaded(const std::string& name) const {
  const auto it = plugins_.find(name);
  return it != plugins_.end() && it->second.state == PluginState::Loaded;
}

PluginStatus PluginRegistry::status(const std::string& name) const {
  const auto it = plugins_.find(name);
  if (it == plugins_.end()) {
    return PluginStatus{name, PluginState::Rejected, "unknown plugin"};
  }
  return PluginStatus{name, it->second.state, it->second.detail};
}

std::vector<PluginStatus> PluginRegistry::statuses() const {
  std::vector<PluginStatus> out;
  for (const auto& [name, entry] : plugins_) {
    out.push_back(PluginStatus{name, entry.state, entry.detail});
  }
  return out;
}

}  // namespace wf
