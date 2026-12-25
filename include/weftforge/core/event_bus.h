#pragma once

// WEFTFORGE core: event bus.
//
// Named events with string payloads at the foundation level; typed event
// structs are layered on top in later milestones. Handlers run outside the
// internal lock, and a throwing handler cannot break delivery to others.

#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace wf {

class EventBus {
 public:
  using Handler = std::function<void(const std::string& event_name, const std::string& payload)>;
  using SubscriptionId = std::uint64_t;

  SubscriptionId subscribe(std::string event_name, Handler handler);
  bool unsubscribe(SubscriptionId id);

  // Delivers the event to all current subscribers; returns how many handlers
  // completed without throwing.
  std::size_t publish(const std::string& event_name, const std::string& payload);

  std::size_t subscriber_count(const std::string& event_name) const;

 private:
  mutable std::mutex mutex_;
  std::map<std::string, std::vector<std::pair<SubscriptionId, Handler>>> handlers_;
  SubscriptionId next_id_ = 1;
};

}  // namespace wf
