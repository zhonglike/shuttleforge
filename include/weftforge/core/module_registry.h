#pragma once

// WEFTFORGE core: module registry.
//
// Engine subsystems register as modules with explicit dependencies.
// Initialization runs in dependency order; if a module fails to initialize,
// already-initialized modules are shut down in reverse order (rollback), so
// the engine never continues in a half-initialized state.

#include <functional>
#include <map>
#include <string>
#include <vector>

#include "weftforge/core/result.h"

namespace wf {

struct ModuleDescriptor {
  std::string name;
  std::string version;
  std::vector<std::string> dependencies;
  std::function<Status()> init;
  std::function<void()> shutdown;
};

class ModuleRegistry {
 public:
  Status register_module(ModuleDescriptor descriptor);

  // Initializes all modules in dependency order. On failure, rolls back.
  Status initialize_all();

  // Shuts down initialized modules in reverse initialization order.
  void shutdown_all();

  bool is_initialized(const std::string& name) const;
  std::vector<std::string> init_order() const { return initialized_; }
  std::size_t module_count() const { return modules_.size(); }

 private:
  Status resolve_order(std::vector<std::string>& order) const;

  std::map<std::string, ModuleDescriptor> modules_;
  std::vector<std::string> initialized_;
};

}  // namespace wf
