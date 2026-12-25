#pragma once
// V1 software-first (PROPOSED, wishlist §5 Agent Runtime Bridge,
// NOT approved scope, self-approval 2026-12-19 GPT unavailable):
// Observation / Action / DeterminismHook skeleton. Pure software:
// no IPC/MCP transport, no thumbnail capture, no ECS wiring yet.
#include <cstdint>
#include <string>
#include <vector>
#include "weftforge/core/result.h"
namespace wf::framework {
struct AgentEntityObs {
  std::uint64_t id = 0; std::string label;
  double x = 0, y = 0, z = 0, distance_m = 0; bool interactable = false;
};
struct AgentObservation {
  std::uint64_t frame = 0;
  std::uint32_t thumb_w = 0, thumb_h = 0;  // 0 = no thumbnail captured
  double cam_x = 0, cam_y = 0, cam_z = 0;
  std::vector<AgentEntityObs> entities;  // sorted by distance asc
};
// Build observation: validates finite coords, computes distances,
// sorts nearest-first, caps at max_entities (0 = unlimited).
Result<AgentObservation> make_observation(
    std::uint64_t frame, double cam_x, double cam_y, double cam_z,
    std::vector<AgentEntityObs> entities, std::size_t max_entities = 0);

enum class AgentActionKind : std::uint8_t { WalkTo = 0, LookAt = 1, SetClockTime = 2 };
struct AgentAction {
  AgentActionKind kind = AgentActionKind::WalkTo;
  std::uint64_t target_id = 0;          // WalkTo entity (0 = use xyz)
  double x = 0, y = 0, z = 0;           // WalkTo/LookAt position
  double clock_hour = 0;                // SetClockTime [0,24)
  Status validate() const;              // named rejects, no side effects
};

// Determinism hook: ESC-pause contract analogue. While paused the
// world must not step except via explicit step_frames budget.
class DeterminismHook {
 public:
  void pause() { paused_ = true; }
  void resume() { paused_ = false; budget_ = 0; }
  bool paused() const { return paused_; }
  // Grant n frames while paused; named reject if not paused / n==0.
  Status step_frames(std::uint32_t n);
  // Called by the frame loop: true if this frame may advance.
  bool consume_frame();
  std::uint32_t budget() const { return budget_; }
  std::uint64_t frames_advanced() const { return advanced_; }
 private:
  bool paused_ = false; std::uint32_t budget_ = 0; std::uint64_t advanced_ = 0;
};

// Action queue: validated on enqueue, FIFO drain, bounded.
class AgentActionQueue {
 public:
  explicit AgentActionQueue(std::size_t capacity = 64) : cap_(capacity) {}
  Status enqueue(const AgentAction& a);
  bool dequeue(AgentAction& out);
  std::size_t size() const { return q_.size() - head_; }
 private:
  std::size_t cap_; std::vector<AgentAction> q_; std::size_t head_ = 0;
};
}  // namespace wf::framework
