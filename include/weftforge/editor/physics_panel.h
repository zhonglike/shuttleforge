#pragma once

// WEFTFORGE editor: Physics Observatory panel model
// (WF-M5-009 P2).
//
// Three pieces, all editor-side (never linked into games; the
// no-editor-symbols audit covers the runtime libraries):
//
// 1. PhysicsDebugBuffer — the producer/consumer channel between
//    the physics host (producer: publishes immutable debug
//    frames after steps) and editor panels (consumers: acquire
//    the latest frame and read it lock-free). Publish/acquire
//    hold the mutex only for a shared_ptr swap, so a UI refresh
//    storm can never stall the physics thread beyond that swap.
//    The buffer is bound to one world token at a time: frames
//    published under a stale token (previous world) are rejected
//    and counted, never shown. Capacity is one latest frame plus
//    accounting — retained bytes are bounded by one frame.
//
// 2. Anomaly browser query — pure filtering over the P1 event
//    ring: by kind, step range, body, and stage. Ring loss is
//    computed from event sequences + the overflow counter and
//    reported with every query result; a partial ring is never
//    presented as complete history.
//
// 3. PhysicsPanelModel — the panel's non-UI state: attachment
//    to one PhysicsWorld (non-owning, host contract like the
//    minimap), throttled refresh (UI frame rate never drives
//    physics sampling; refresh only reads already-recorded
//    data), cached snapshot/frame/events, viz toggles, and
//    derived series (stage history, iteration stats) computed
//    from the snapshot window. Detach/shutdown clears every
//    cached byte and the world pointer.

#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "weftforge/physics/physics_debug.h"
#include "weftforge/physics/physics_observatory.h"
#include "weftforge/physics/physics_world.h"

namespace wf::editor {

// --- Producer/consumer debug buffer -----------------------------------------

class PhysicsDebugBuffer {
 public:
  struct Stats {
    std::uint64_t published = 0;        // accepted publishes
    std::uint64_t rejected_stale = 0;   // wrong-token publishes
    std::uint64_t acquired = 0;         // consumer acquires
    std::uint64_t token = 0;            // bound world token (0 = unbound)
    std::size_t subscribers = 0;
    bool has_frame = false;
  };

  // RAII subscription: destroying it unsubscribes. Subscribing
  // the same id twice is idempotent (one subscription, no
  // double accounting — P2-08).
  struct Subscription {
    PhysicsDebugBuffer* buffer = nullptr;
    std::uint64_t id = 0;
    Subscription() = default;
    Subscription(PhysicsDebugBuffer* b, std::uint64_t i) : buffer(b), id(i) {}
    Subscription(const Subscription&) = delete;
    Subscription& operator=(const Subscription&) = delete;
    Subscription(Subscription&& other) noexcept : buffer(other.buffer), id(other.id) {
      other.buffer = nullptr;
    }
    Subscription& operator=(Subscription&& other) noexcept {
      reset();
      buffer = other.buffer;
      id = other.id;
      other.buffer = nullptr;
      return *this;
    }
    ~Subscription() { reset(); }
    void reset() {
      if (buffer != nullptr) buffer->unsubscribe(id);
      buffer = nullptr;
    }
    bool active() const { return buffer != nullptr; }
  };

  // Binds the buffer to a world token (host-chosen, nonzero,
  // unique per world attachment). Binding clears any frame from
  // the previous world. Token 0 unbinds and clears.
  void bind(std::uint64_t world_token);
  std::uint64_t token() const;

  // Producer side. The frame must have been built from the
  // bound world; `world_token` must match the binding or the
  // publish is rejected (stale producer after a world switch).
  // Returns false when rejected. Never blocks beyond the swap.
  bool publish(std::uint64_t world_token,
               std::shared_ptr<const physics::PhysicsDebugFrame> frame);

  // Consumer side: latest frame + its publish sequence (0 when
  // no frame). The returned frame is immutable and stays valid
  // after later publishes, world switches, and world destruction.
  std::shared_ptr<const physics::PhysicsDebugFrame> acquire(std::uint64_t* sequence = nullptr);

  Subscription subscribe(std::uint64_t subscriber_id);
  void unsubscribe(std::uint64_t subscriber_id);

  // Releases the retained frame and all accounting (editor
  // close / world detach). Subscriptions stay registered but
  // observe an empty buffer.
  void clear();
  Stats stats() const;
  // Bytes retained by the buffer (latest frame payload estimate).
  std::uint64_t retained_bytes() const;

 private:
  mutable std::mutex mutex_;
  std::shared_ptr<const physics::PhysicsDebugFrame> latest_;
  std::uint64_t token_ = 0;
  std::uint64_t publish_sequence_ = 0;
  std::uint64_t published_ = 0;
  std::uint64_t rejected_stale_ = 0;
  std::uint64_t acquired_ = 0;
  std::vector<std::uint64_t> subscribers_;
};

// --- Anomaly event browser ----------------------------------------------------

struct AnomalyFilter {
  std::optional<physics::AnomalyKind> kind;
  std::uint64_t step_min = 0;
  std::uint64_t step_max = ~0ull;
  std::optional<physics::BodyId> body;
  std::optional<int> stage;  // PhysicsStage ordinal
  std::size_t max_results = 512;
};

struct AnomalyQueryResult {
  std::vector<physics::AnomalyEvent> matches;  // oldest first
  std::size_t total_in_ring = 0;
  std::size_t total_matching = 0;  // before max_results cap
  bool truncated_by_cap = false;
  // Loss accounting: events the ring overwrote before this
  // query (overflow counter + sequence gap agree by
  // construction; both are reported).
  std::uint64_t lost_events = 0;
  std::uint64_t first_sequence = 0;  // oldest retained (0 = empty)
  std::uint64_t last_sequence = 0;
  std::uint64_t sequence_gap = 0;  // last - first + 1 - retained
};

AnomalyQueryResult query_anomaly_events(const std::vector<physics::AnomalyEvent>& events,
                                        const physics::AnomalySummary& summary,
                                        const AnomalyFilter& filter);

// --- Panel model --------------------------------------------------------------

enum class PhysicsPanelTab {
  Overview = 0,
  Stages,
  ContactsIslands,
  History,
  Memory,
  Cook,
  Regions,
  Persistence,
  Anomalies,
  DebugView,
  Count,
};
const char* to_string(PhysicsPanelTab tab);

struct PhysicsVizToggles {
  bool contacts = true;
  bool normals = true;
  bool body_aabbs = true;
  bool islands = true;
  bool sleep_tint = true;
  bool region_bounds = true;
  bool viewport_overlay = false;
};

// Iteration statistics derived from the snapshot window (the
// solver's actually-used iteration counts, P1 records).
struct IterationStats {
  std::uint32_t velocity_max = 0;
  double velocity_mean = 0.0;
  std::uint32_t position_max = 0;
  double position_mean = 0.0;
  std::uint32_t substeps_max = 0;
  std::size_t samples = 0;
};

class PhysicsPanelModel {
 public:
  PhysicsPanelModel() = default;
  PhysicsPanelModel(const PhysicsPanelModel&) = delete;
  PhysicsPanelModel& operator=(const PhysicsPanelModel&) = delete;
  ~PhysicsPanelModel();

  // Attaches to a live PhysicsWorld (non-owning; the world must
  // outlive the attachment or detach() must be called first —
  // the minimap host contract). Each attach mints a fresh world
  // token and rebinds the debug buffer, so frames from a
  // previous world can never be displayed.
  void attach(physics::PhysicsWorld* world);
  void detach();
  bool attached() const { return world_ != nullptr; }
  std::uint64_t world_token() const { return world_token_; }
  PhysicsDebugBuffer& buffer() { return buffer_; }
  const PhysicsDebugBuffer& buffer() const { return buffer_; }

  // Producer step for hosts that step physics themselves:
  // builds a debug frame from the attached world and publishes
  // it. Called by the host after stepping, never by the UI.
  bool publish_debug_frame(const physics::DebugFrameCaps& caps = physics::DebugFrameCaps{});

  // Consumer refresh: pulls a fresh snapshot + events + latest
  // frame when due (throttled to refresh_hz). Returns true when
  // new data was pulled. Refresh reads recorded data only; it
  // never records steps or changes physics sampling.
  bool refresh_if_due(double now_seconds);
  // Unconditional refresh (tests, explicit user action).
  bool refresh_now();
  void set_refresh_hz(double hz) { refresh_hz_ = hz > 0.0 ? hz : 10.0; }
  double refresh_hz() const { return refresh_hz_; }

  bool has_snapshot() const { return snapshot_.has_value(); }
  const physics::PhysicsSnapshot* snapshot() const {
    return snapshot_.has_value() ? &snapshot_.value() : nullptr;
  }
  std::shared_ptr<const physics::PhysicsDebugFrame> debug_frame() const { return frame_; }
  const std::vector<physics::AnomalyEvent>& events() const { return events_; }
  IterationStats iteration_stats() const;
  // Stage history series (oldest first) from the last refresh's
  // window records; empty before the first refresh.
  std::vector<float> stage_series(physics::PhysicsStage stage) const;
  AnomalyQueryResult query_anomalies(const AnomalyFilter& filter) const;

  PhysicsPanelTab tab() const { return tab_; }
  // External tab selection (scripts/tests/hosts): forces the
  // ImGui tab bar to this tab on the next frame. User clicks
  // go through set_tab_rendered and clear the force flag.
  void set_tab(PhysicsPanelTab tab) {
    tab_ = tab;
    tab_force_ = true;
  }
  bool tab_force_pending() const { return tab_force_; }
  void set_tab_rendered(PhysicsPanelTab tab) {
    tab_ = tab;
    tab_force_ = false;
  }
  PhysicsVizToggles& viz() { return viz_; }
  const PhysicsVizToggles& viz() const { return viz_; }
  AnomalyFilter& anomaly_filter() { return anomaly_filter_; }
  const AnomalyFilter& anomaly_filter() const { return anomaly_filter_; }

  std::uint64_t refresh_count() const { return refresh_count_; }
  std::uint64_t frame_build_count() const { return frame_build_count_; }
  std::uint64_t snapshot_error_count() const { return snapshot_error_count_; }
  const std::string& last_error() const { return last_error_; }
  // Bytes retained by cached panel data (snapshot + events +
  // window + frame). Zero after detach.
  std::uint64_t retained_bytes() const;

 private:
  bool pull();

  physics::PhysicsWorld* world_ = nullptr;
  std::uint64_t world_token_ = 0;
  std::uint64_t next_token_ = 1;
  PhysicsDebugBuffer buffer_;
  PhysicsDebugBuffer::Subscription subscription_;

  std::optional<physics::PhysicsSnapshot> snapshot_;
  std::vector<physics::AnomalyEvent> events_;
  std::uint64_t last_events_emitted_ = ~std::uint64_t{0};
  std::shared_ptr<const physics::PhysicsDebugFrame> frame_;
  std::uint64_t frame_sequence_ = 0;

  PhysicsPanelTab tab_ = PhysicsPanelTab::Overview;
  bool tab_force_ = false;
  PhysicsVizToggles viz_{};
  AnomalyFilter anomaly_filter_{};
  double refresh_hz_ = 10.0;
  double last_refresh_seconds_ = -1.0;
  std::uint64_t refresh_count_ = 0;
  std::uint64_t frame_build_count_ = 0;
  std::uint64_t snapshot_error_count_ = 0;
  std::string last_error_;
};

}  // namespace wf::editor
