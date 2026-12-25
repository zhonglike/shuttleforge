#include "weftforge/framework/agent_bridge.h"
#include <algorithm>
#include <cmath>
namespace wf::framework {
namespace {
bool fin(double v) { return std::isfinite(v); }
Status bad(const char* m) { return make_error(ErrorCode::InvalidArgument, m); }
}  // namespace
Result<AgentObservation> make_observation(std::uint64_t frame, double cx,
    double cy, double cz, std::vector<AgentEntityObs> e, std::size_t max_e) {
  if (!fin(cx) || !fin(cy) || !fin(cz))
    return make_error(ErrorCode::InvalidArgument, "agent_obs: non-finite camera");
  for (auto& it : e) {
    if (!fin(it.x) || !fin(it.y) || !fin(it.z) || it.label.empty())
      return make_error(ErrorCode::InvalidArgument, "agent_obs: bad entity");
    double dx = it.x - cx, dy = it.y - cy, dz = it.z - cz;
    it.distance_m = std::sqrt(dx * dx + dy * dy + dz * dz);
  }
  std::sort(e.begin(), e.end(), [](const AgentEntityObs& a, const AgentEntityObs& b) {
    if (a.distance_m != b.distance_m) return a.distance_m < b.distance_m;
    return a.id < b.id;  // deterministic tie-break
  });
  if (max_e && e.size() > max_e) e.resize(max_e);
  AgentObservation o; o.frame = frame; o.cam_x = cx; o.cam_y = cy; o.cam_z = cz;
  o.entities = std::move(e);
  return o;
}
Status AgentAction::validate() const {
  switch (kind) {
    case AgentActionKind::WalkTo:
      if (target_id == 0 && !(fin(x) && fin(y) && fin(z)))
        return bad("agent_action: WalkTo needs target or finite xyz");
      return Status{};
    case AgentActionKind::LookAt:
      if (!(fin(x) && fin(y) && fin(z))) return bad("agent_action: LookAt non-finite");
      return Status{};
    case AgentActionKind::SetClockTime:
      if (!fin(clock_hour) || clock_hour < 0 || clock_hour >= 24)
        return bad("agent_action: SetClockTime hour out of [0,24)");
      return Status{};
  }
  return bad("agent_action: unknown kind");
}
Status DeterminismHook::step_frames(std::uint32_t n) {
  if (!paused_) return bad("determinism_hook: step_frames while running");
  if (n == 0) return bad("determinism_hook: zero frame budget");
  budget_ += n; return Status{};
}
bool DeterminismHook::consume_frame() {
  if (!paused_) { ++advanced_; return true; }
  if (budget_ == 0) return false;
  --budget_; ++advanced_; return true;
}
Status AgentActionQueue::enqueue(const AgentAction& a) {
  if (auto s = a.validate(); !s.ok()) return s;
  if (size() >= cap_) return make_error(ErrorCode::CapacityExceeded, "agent_queue: full");
  q_.push_back(a); return Status{};
}
bool AgentActionQueue::dequeue(AgentAction& out) {
  if (head_ >= q_.size()) return false;
  out = q_[head_++];
  if (head_ == q_.size()) { q_.clear(); head_ = 0; }
  return true;
}
}  // namespace wf::framework
