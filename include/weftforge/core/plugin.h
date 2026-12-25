#pragma once

// WEFTFORGE core: plugin foundation (WF-M1-007).
//
// Safe, evolvable plugin interface first: manifests with semantic versions,
// engine API version checks, dependency resolution, lifecycle management and
// failure isolation. Registration is static in M1 (no dynamic loading, no
// hot unload) until an ABI compatibility strategy is designed; claiming a
// stable plugin ABI before that would be dishonest. Plugins receive a
// PluginContext (events, config view, scoped logging) and never access
// engine-internal storage.

#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "weftforge/core/config.h"
#include "weftforge/core/event_bus.h"
#include "weftforge/core/result.h"

namespace wf {

inline constexpr std::uint32_t kPluginApiVersion = 1;

struct PluginVersion {
  std::uint32_t major = 0;
  std::uint32_t minor = 0;
  std::uint32_t patch = 0;
};

Result<PluginVersion> parse_plugin_version(const std::string& text);
int compare_versions(const PluginVersion& a, const PluginVersion& b);  // <0, 0, >0
std::string to_string(const PluginVersion& version);

struct PluginDependency {
  std::string name;
  PluginVersion min_version;
};

struct PluginManifest {
  std::string name;
  PluginVersion version;
  std::uint32_t api_version = 0;
  std::vector<PluginDependency> dependencies;
  std::string description;
};

// Manifest text format (key = value):
//   name = my_plugin
//   version = 1.2.0
//   api_version = 1
//   description = ...
//   depends = other_plugin>=1.0.0   (repeatable)
Result<PluginManifest> parse_plugin_manifest(const std::string& text);

class PluginContext {
 public:
  PluginContext(EventBus& events, const Config& config, std::string plugin_name)
      : events_(events), config_(config), plugin_name_(std::move(plugin_name)) {}

  EventBus& events() { return events_; }
  const Config& config() const { return config_; }
  const std::string& plugin_name() const { return plugin_name_; }
  void log_info(const std::string& message) const;
  void log_error(const std::string& message) const;

 private:
  EventBus& events_;
  const Config& config_;
  std::string plugin_name_;
};

enum class PluginState { Registered, Loaded, Failed, Rejected };

struct PluginStatus {
  std::string name;
  PluginState state = PluginState::Registered;
  std::string detail;
};

class PluginRegistry {
 public:
  using InitFn = std::function<Status(PluginContext&)>;
  using ShutdownFn = std::function<void()>;

  Status register_plugin(PluginManifest manifest, InitFn init, ShutdownFn shutdown);

  // Resolves dependencies and loads plugins in dependency order. Individual
  // plugin failures are recorded in their status and never crash the core;
  // dependents of failed/rejected plugins are rejected. Returns Ok when the
  // load process completed (inspect statuses for per-plugin outcomes).
  Status load_all(EventBus& events, const Config& config);

  void unload_all();

  bool is_loaded(const std::string& name) const;
  PluginStatus status(const std::string& name) const;
  std::vector<PluginStatus> statuses() const;
  std::size_t plugin_count() const { return plugins_.size(); }

 private:
  struct Entry {
    PluginManifest manifest;
    InitFn init;
    ShutdownFn shutdown;
    PluginState state = PluginState::Registered;
    std::string detail;
  };

  std::map<std::string, Entry> plugins_;
  std::vector<std::string> load_order_;
};

}  // namespace wf
