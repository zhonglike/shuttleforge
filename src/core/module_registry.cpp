#include "weftforge/core/module_registry.h"

#include <algorithm>
#include <set>

namespace wf {

Status ModuleRegistry::register_module(ModuleDescriptor descriptor) {
  if (descriptor.name.empty()) {
    return make_error(ErrorCode::InvalidArgument, "module name must not be empty");
  }
  if (modules_.find(descriptor.name) != modules_.end()) {
    return make_error(ErrorCode::AlreadyExists, "module already registered: " + descriptor.name);
  }
  const std::string name = descriptor.name;
  modules_.emplace(name, std::move(descriptor));
  return ok_status();
}

Status ModuleRegistry::resolve_order(std::vector<std::string>& order) const {
  std::set<std::string> done;
  std::set<std::string> visiting;

  std::function<Status(const std::string&)> visit = [&](const std::string& name) -> Status {
    if (done.count(name) != 0) {
      return ok_status();
    }
    if (visiting.count(name) != 0) {
      return make_error(ErrorCode::InvalidArgument, "module dependency cycle at: " + name);
    }
    const auto it = modules_.find(name);
    if (it == modules_.end()) {
      return make_error(ErrorCode::DependencyMissing, "missing module dependency: " + name);
    }
    visiting.insert(name);
    for (const std::string& dependency : it->second.dependencies) {
      if (auto status = visit(dependency); !status) {
        return status;
      }
    }
    visiting.erase(name);
    done.insert(name);
    order.push_back(name);
    return ok_status();
  };

  for (const auto& [name, descriptor] : modules_) {
    (void)descriptor;
    if (auto status = visit(name); !status) {
      return status;
    }
  }
  return ok_status();
}

Status ModuleRegistry::initialize_all() {
  std::vector<std::string> order;
  if (auto status = resolve_order(order); !status) {
    return status;
  }
  for (const std::string& name : order) {
    ModuleDescriptor& descriptor = modules_.at(name);
    if (descriptor.init) {
      if (auto status = descriptor.init(); !status) {
        shutdown_all();
        return make_error(status.error().code,
                          "module init failed [" + name + "]: " + status.error().message);
      }
    }
    initialized_.push_back(name);
  }
  return ok_status();
}

void ModuleRegistry::shutdown_all() {
  for (auto it = initialized_.rbegin(); it != initialized_.rend(); ++it) {
    ModuleDescriptor& descriptor = modules_.at(*it);
    if (descriptor.shutdown) {
      descriptor.shutdown();
    }
  }
  initialized_.clear();
}

bool ModuleRegistry::is_initialized(const std::string& name) const {
  return std::find(initialized_.begin(), initialized_.end(), name) != initialized_.end();
}

}  // namespace wf
