// WEFTFORGE editor: Physics Observatory panel model
// (WF-M5-009 P2). See physics_panel.h for the contract.

#include "weftforge/editor/physics_panel.h"

#include <algorithm>

namespace wf::editor {

// --- PhysicsDebugBuffer -----------------------------------------------------

void PhysicsDebugBuffer::bind(std::uint64_t world_token) {
  std::lock_guard<std::mutex> lock(mutex_);
  token_ = world_token;
  latest_.reset();
  publish_sequence_ = 0;
}

std::uint64_t PhysicsDebugBuffer::token() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return token_;
}

bool PhysicsDebugBuffer::publish(
    std::uint64_t world_token, std::shared_ptr<const physics::PhysicsDebugFrame> frame) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (world_token == 0 || world_token != token_ || frame == nullptr) {
    ++rejected_stale_;
    return false;
  }
  latest_ = std::move(frame);
  ++publish_sequence_;
  ++published_;
  return true;
}

std::shared_ptr<const physics::PhysicsDebugFrame> PhysicsDebugBuffer::acquire(
    std::uint64_t* sequence) {
  std::lock_guard<std::mutex> lock(mutex_);
  ++acquired_;
  if (sequence != nullptr) *sequence = publish_sequence_;
  return latest_;
}

PhysicsDebugBuffer::Subscription PhysicsDebugBuffer::subscribe(std::uint64_t subscriber_id) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (std::find(subscribers_.begin(), subscribers_.end(), subscriber_id) ==
      subscribers_.end()) {
    subscribers_.push_back(subscriber_id);
  }
  return Subscription(this, subscriber_id);
}

void PhysicsDebugBuffer::unsubscribe(std::uint64_t subscriber_id) {
  std::lock_guard<std::mutex> lock(mutex_);
  subscribers_.erase(
      std::remove(subscribers_.begin(), subscribers_.end(), subscriber_id),
      subscribers_.end());
}

void PhysicsDebugBuffer::clear() {
  std::lock_guard<std::mutex> lock(mutex_);
  latest_.reset();
  publish_sequence_ = 0;
  published_ = 0;
  rejected_stale_ = 0;
  acquired_ = 0;
}

PhysicsDebugBuffer::Stats PhysicsDebugBuffer::stats() const {
  std::lock_guard<std::mutex> lock(mutex_);
  Stats out;
  out.published = published_;
  out.rejected_stale = rejected_stale_;
  out.acquired = acquired_;
  out.token = token_;
  out.subscribers = subscribers_.size();
  out.has_frame = latest_ != nullptr;
  return out;
}

std::uint64_t PhysicsDebugBuffer::retained_bytes() const {
  std::lock_guard<std::mutex> lock(mutex_);
  if (latest_ == nullptr) return 0;
  const physics::PhysicsDebugFrame& frame = *latest_;
  std::uint64_t bytes = sizeof(physics::PhysicsDebugFrame);
  bytes += frame.contacts.capacity() * sizeof(physics::DebugContactPoint);
  bytes += frame.bodies.capacity() * sizeof(physics::DebugBody);
  bytes += frame.islands.capacity() * sizeof(physics::DebugIsland);
  bytes += frame.regions.capacity() * sizeof(physics::DebugRegion);
  return bytes;
}

// --- Anomaly browser ----------------------------------------------------------

AnomalyQueryResult query_anomaly_events(const std::vector<physics::AnomalyEvent>& events,
                                        const physics::AnomalySummary& summary,
                                        const AnomalyFilter& filter) {
  AnomalyQueryResult out;
  out.total_in_ring = events.size();
  out.lost_events = summary.events_dropped_overflow;
  if (!events.empty()) {
    out.first_sequence = events.front().sequence;
    out.last_sequence = events.back().sequence;
    const std::uint64_t span = out.last_sequence - out.first_sequence + 1;
    out.sequence_gap = span > events.size() ? span - events.size() : 0;
  }
  for (const physics::AnomalyEvent& event : events) {
    if (filter.kind.has_value() && event.kind != filter.kind.value()) continue;
    if (event.step_index < filter.step_min || event.step_index > filter.step_max) continue;
    if (filter.body.has_value() && event.body != filter.body.value()) continue;
    if (filter.stage.has_value() && event.stage != filter.stage.value()) continue;
    ++out.total_matching;
    if (out.matches.size() < filter.max_results) {
      out.matches.push_back(event);
    }
  }
  out.truncated_by_cap = out.total_matching > out.matches.size();
  return out;
}

// --- Panel model ---------------------------------------------------------------

const char* to_string(PhysicsPanelTab tab) {
  switch (tab) {
    case PhysicsPanelTab::Overview: return "Overview";
    case PhysicsPanelTab::Stages: return "Stages";
    case PhysicsPanelTab::ContactsIslands: return "Contacts & Islands";
    case PhysicsPanelTab::History: return "History";
    case PhysicsPanelTab::Memory: return "Memory";
    case PhysicsPanelTab::Cook: return "Cook";
    case PhysicsPanelTab::Regions: return "Regions";
    case PhysicsPanelTab::Persistence: return "Persistence";
    case PhysicsPanelTab::Anomalies: return "Anomalies";
    case PhysicsPanelTab::DebugView: return "Debug View";
    case PhysicsPanelTab::Count: return "Count";
  }
  return "Unknown";
}

PhysicsPanelModel::~PhysicsPanelModel() { detach(); }

void PhysicsPanelModel::attach(physics::PhysicsWorld* world) {
  detach();
  world_ = world;
  if (world_ == nullptr) return;
  world_token_ = next_token_++;
  buffer_.bind(world_token_);
  subscription_ = buffer_.subscribe(1);
}

void PhysicsPanelModel::detach() {
  subscription_.reset();
  buffer_.bind(0);
  buffer_.clear();
  world_ = nullptr;
  world_token_ = 0;
  snapshot_.reset();
  events_.clear();
  last_events_emitted_ = ~std::uint64_t{0};
  events_.shrink_to_fit();
  frame_.reset();
  frame_sequence_ = 0;
  last_refresh_seconds_ = -1.0;
  last_error_.clear();
}

bool PhysicsPanelModel::publish_debug_frame(const physics::DebugFrameCaps& caps) {
  if (world_ == nullptr) return false;
  auto frame = std::make_shared<const physics::PhysicsDebugFrame>(world_->debug_frame(caps));
  ++frame_build_count_;
  return buffer_.publish(world_token_, std::move(frame));
}

bool PhysicsPanelModel::pull() {
  if (world_ == nullptr) return false;
  auto snapshot = world_->observatory_snapshot();
  if (!snapshot) {
    ++snapshot_error_count_;
    last_error_ = snapshot.error().message;
    return false;
  }
  snapshot_ = std::move(snapshot.value());
  // The event ring only changes when new events are emitted;
  // skip the copy (and its allocation) on quiet refreshes.
  if (snapshot_->anomalies.events_emitted != last_events_emitted_) {
    events_ = world_->observatory().anomaly_events();
    last_events_emitted_ = snapshot_->anomalies.events_emitted;
  }
  frame_ = buffer_.acquire(&frame_sequence_);
  last_error_.clear();
  ++refresh_count_;
  return true;
}

bool PhysicsPanelModel::refresh_now() {
  last_refresh_seconds_ = 0.0;
  return pull();
}

bool PhysicsPanelModel::refresh_if_due(double now_seconds) {
  if (world_ == nullptr) return false;
  if (last_refresh_seconds_ >= 0.0 &&
      now_seconds - last_refresh_seconds_ < 1.0 / refresh_hz_) {
    return false;
  }
  last_refresh_seconds_ = now_seconds;
  return pull();
}

IterationStats PhysicsPanelModel::iteration_stats() const {
  IterationStats out;
  if (!snapshot_.has_value()) return out;
  out.samples = snapshot_->window_records.size();
  double velocity_sum = 0.0;
  double position_sum = 0.0;
  for (const physics::PhysicsStepRecord& record : snapshot_->window_records) {
    out.velocity_max = std::max(out.velocity_max, record.velocity_iterations_used);
    out.position_max = std::max(out.position_max, record.position_iterations_used);
    out.substeps_max = std::max(out.substeps_max, record.substeps_used);
    velocity_sum += record.velocity_iterations_used;
    position_sum += record.position_iterations_used;
  }
  if (out.samples > 0) {
    out.velocity_mean = velocity_sum / static_cast<double>(out.samples);
    out.position_mean = position_sum / static_cast<double>(out.samples);
  }
  return out;
}

std::vector<float> PhysicsPanelModel::stage_series(physics::PhysicsStage stage) const {
  std::vector<float> out;
  if (!snapshot_.has_value()) return out;
  out.reserve(snapshot_->window_records.size());
  const std::size_t index = static_cast<std::size_t>(stage);
  for (const physics::PhysicsStepRecord& record : snapshot_->window_records) {
    out.push_back(static_cast<float>(record.stage_ms[index]));
  }
  return out;
}

AnomalyQueryResult PhysicsPanelModel::query_anomalies(const AnomalyFilter& filter) const {
  const physics::AnomalySummary summary =
      snapshot_.has_value() ? snapshot_->anomalies : physics::AnomalySummary{};
  return query_anomaly_events(events_, summary, filter);
}

std::uint64_t PhysicsPanelModel::retained_bytes() const {
  std::uint64_t bytes = buffer_.retained_bytes();
  bytes += events_.capacity() * sizeof(physics::AnomalyEvent);
  if (snapshot_.has_value()) {
    bytes += sizeof(physics::PhysicsSnapshot);
    bytes += snapshot_->region_splits.capacity() * sizeof(physics::RegionSplit);
    bytes += snapshot_->region_waits.capacity() * sizeof(physics::RegionWaitRecord);
    bytes += snapshot_->window_records.capacity() * sizeof(physics::PhysicsStepRecord);
  }
  return bytes;
}

}  // namespace wf::editor
