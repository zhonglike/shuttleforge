#include "weftforge/core/event_bus.h"

namespace wf {

EventBus::SubscriptionId EventBus::subscribe(std::string event_name, Handler handler) {
  std::lock_guard<std::mutex> lock(mutex_);
  const SubscriptionId id = next_id_++;
  handlers_[std::move(event_name)].emplace_back(id, std::move(handler));
  return id;
}

bool EventBus::unsubscribe(SubscriptionId id) {
  std::lock_guard<std::mutex> lock(mutex_);
  for (auto& [name, list] : handlers_) {
    for (auto it = list.begin(); it != list.end(); ++it) {
      if (it->first == id) {
        list.erase(it);
        return true;
      }
    }
  }
  return false;
}

std::size_t EventBus::publish(const std::string& event_name, const std::string& payload) {
  std::vector<Handler> snapshot;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = handlers_.find(event_name);
    if (it == handlers_.end()) {
      return 0;
    }
    snapshot.reserve(it->second.size());
    for (const auto& [id, handler] : it->second) {
      snapshot.push_back(handler);
    }
  }
  std::size_t delivered = 0;
  for (const auto& handler : snapshot) {
    try {
      handler(event_name, payload);
      ++delivered;
    } catch (...) {
      // A faulty handler must not break the bus or other subscribers.
    }
  }
  return delivered;
}

std::size_t EventBus::subscriber_count(const std::string& event_name) const {
  std::lock_guard<std::mutex> lock(mutex_);
  const auto it = handlers_.find(event_name);
  return it == handlers_.end() ? 0 : it->second.size();
}

}  // namespace wf
