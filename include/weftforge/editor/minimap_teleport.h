#pragma once

// WEFTFORGE editor: Debug Minimap click-to-teleport controller
// (WF-EDITOR-001 Phase C; stage verdict
// docs/reviews/WORLD_001_C_STAGE_VERDICT.md).
//
// Clicks become formal TeleportService requests — the controller
// never writes actor positions, never touches the partition or
// physics directly (contact invalidation rides the WORLD D
// adapter path inside the service commit). Repeat clicks cancel
// the active request first (synchronous protection release),
// then resend: explicit and traceable, per design section 8.
// The status view is derived from TeleportService::poll; a
// request that was merely issued is never presented as a
// successful teleport, failures always carry their reason, and
// landing grades use the service's honest names (GroundOnly is
// never displayed as safe or PhysicsValidated).
//
// The host drives partition/service/physics updates; the
// controller only issues requests and refreshes presentation
// state (refresh_status). Source audit:
// tools/check_minimap_readonly.py (CTest minimap_readonly_audit).

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include "weftforge/core/result.h"
#include "weftforge/editor/minimap.h"
#include "weftforge/world/teleport_service.h"

namespace wf::editor {

enum class MinimapTeleportTarget { Player, Selected };

// Destination marker color, distinct from every chunk-state
// color and from the player/selected marker colors.
MinimapColor minimap_destination_color();

// Machine-readable state/reason names for UI text and script
// assertions. Never returns "safe" for any grade (grade text
// comes from world::to_string(LandingGrade)).
const char* teleport_state_name(world::TeleportState state);
const char* teleport_reason_name(world::TeleportFailReason reason);

struct MinimapTeleportStatusView {
  bool service_attached = false;
  bool has_request = false;
  world::TeleportHandle handle;
  world::TeleportState state = world::TeleportState::Requested;
  world::TeleportFailReason reason = world::TeleportFailReason::None;
  bool active = false;  // has_request && !is_terminal(state)
  world::WorldObjectId actor;
  world::WorldPosition destination;
  world::WorldPosition landing;
  std::size_t pending_chunks = 0;
  world::LandingGrade landing_grade = world::LandingGrade::Unknown;
  world::FootprintSource footprint_source = world::FootprintSource::PhaseBCDefault;
  double footprint_radius_m = 0.0;
  double waited_sim_seconds = 0.0;
  std::string state_text = "none";
  std::string reason_text;  // failure/cancel reason; empty while healthy
  std::string grade_text = "unknown";
  std::string detail;
  std::string last_action;     // e.g. "cancelled #3 (repeat click), issued #4"
  std::string last_rejection;  // last request()/click rejection message
  std::uint64_t events_seen = 0;
};

class MinimapTeleportController {
 public:
  void attach_service(world::TeleportService* service);
  void attach_instance(const world::WorldInstance* instance);
  bool service_attached() const { return service_ != nullptr; }
  world::TeleportService* service() const { return service_; }

  void set_target(MinimapTeleportTarget target) { target_ = target; }
  MinimapTeleportTarget target() const { return target_; }
  void set_landing_policy(world::LandingPolicyKind policy,
                          bool ground_only_satisfies_reject_if_unsafe) {
    landing_policy_ = policy;
    ground_only_satisfies_ = ground_only_satisfies_reject_if_unsafe;
  }
  world::LandingPolicyKind landing_policy() const { return landing_policy_; }
  bool ground_only_satisfies() const { return ground_only_satisfies_; }
  void set_timeout_seconds(double seconds) { timeout_seconds_ = seconds; }
  void set_search_radius_m(double radius) { search_radius_m_ = radius; }

  // Issues a teleport for the configured target actor to
  // (world_x, actor_y, world_z). The landing provider adjusts Y
  // and validates support at commit. Returns the service status;
  // rejections are recorded in the view (last_rejection).
  Status click_at_world(double world_x, double world_z,
                        world::WorldObjectId player_actor,
                        world::WorldObjectId selected_actor);
  // Same, from canvas pixels through the view transform.
  Status click_at_map_pixel(const MinimapView& view, float px, float py,
                            world::WorldObjectId player_actor,
                            world::WorldObjectId selected_actor);

  Status cancel_active();

  // Polls the service, drains events, refreshes the view. Safe
  // to call every frame; does not drive streaming or commits.
  void refresh_status();
  const MinimapTeleportStatusView& status_view() const { return view_; }

  // Destination marker for panel drawing: the requested
  // destination while active, the actual landing after commit.
  std::optional<world::WorldPosition> destination_marker() const;

 private:
  Status issue_request(world::WorldObjectId actor,
                       const world::WorldPosition& destination);

  world::TeleportService* service_ = nullptr;
  const world::WorldInstance* instance_ = nullptr;
  MinimapTeleportTarget target_ = MinimapTeleportTarget::Player;
  world::LandingPolicyKind landing_policy_ = world::LandingPolicyKind::FindSafeLanding;
  bool ground_only_satisfies_ = false;
  double timeout_seconds_ = 30.0;
  double search_radius_m_ = 80.0;
  MinimapTeleportStatusView view_;
};

}  // namespace wf::editor
