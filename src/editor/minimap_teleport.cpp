// WEFTFORGE editor: Debug Minimap click-to-teleport controller
// (WF-EDITOR-001 Phase C). Clicks go through the formal
// TeleportService API only; this file contains no position
// writes, no partition mutation, and no physics access
// (audited by tools/check_minimap_readonly.py).

#include "weftforge/editor/minimap_teleport.h"

#include <cmath>

namespace wf::editor {
namespace {

std::string handle_text(world::TeleportHandle handle) {
  return "#" + std::to_string(handle.id);
}

}  // namespace

MinimapColor minimap_destination_color() {
  return MinimapColor{1.0f, 0.85f, 0.2f, 1.0f};  // amber
}

const char* teleport_state_name(world::TeleportState state) {
  switch (state) {
    case world::TeleportState::Requested:
      return "requested";
    case world::TeleportState::PreparingDestination:
      return "preparing_destination";
    case world::TeleportState::WaitingForStreaming:
      return "waiting_for_streaming";
    case world::TeleportState::QueuedForCommit:
      return "queued_for_commit";
    case world::TeleportState::Completed:
      return "completed";
    case world::TeleportState::Failed:
      return "failed";
    case world::TeleportState::Cancelled:
      return "cancelled";
  }
  return "requested";
}

const char* teleport_reason_name(world::TeleportFailReason reason) {
  switch (reason) {
    case world::TeleportFailReason::None:
      return "none";
    case world::TeleportFailReason::InvalidRequest:
      return "invalid_request";
    case world::TeleportFailReason::ActorNotFound:
      return "actor_not_found";
    case world::TeleportFailReason::ActorDestroyed:
      return "actor_destroyed";
    case world::TeleportFailReason::DestinationLoadFailed:
      return "destination_load_failed";
    case world::TeleportFailReason::Timeout:
      return "timeout";
    case world::TeleportFailReason::LandingRejected:
      return "landing_rejected";
    case world::TeleportFailReason::AdapterRejected:
      return "adapter_rejected";
    case world::TeleportFailReason::WorldShutDown:
      return "world_shut_down";
    case world::TeleportFailReason::ProtectionCapacityExceeded:
      return "protection_capacity_exceeded";
    case world::TeleportFailReason::CommitConsistencyError:
      return "commit_consistency_error";
  }
  return "none";
}

void MinimapTeleportController::attach_service(world::TeleportService* service) {
  service_ = service;
  view_.service_attached = service_ != nullptr;
  if (service_ == nullptr) {
    view_.has_request = false;
    view_.active = false;
    view_.state_text = "none";
    view_.last_action = "teleport service detached";
  }
}

void MinimapTeleportController::attach_instance(
    const world::WorldInstance* instance) {
  instance_ = instance;
}

Status MinimapTeleportController::issue_request(
    world::WorldObjectId actor, const world::WorldPosition& destination) {
  world::TeleportRequest request;
  request.actor = actor;
  request.destination = destination;
  request.target_orientation = Quat::identity();
  request.velocity_policy = world::VelocityPolicyKind::ClearVelocity;
  request.timeout_seconds = timeout_seconds_;
  request.landing_policy = landing_policy_;
  request.ground_only_satisfies_reject_if_unsafe = ground_only_satisfies_;
  request.landing_search_radius_m = search_radius_m_;
  request.source = "minimap";

  auto issued = service_->request(request);
  if (!issued) {
    view_.last_rejection = issued.error().message;
    return issued.error();
  }
  view_.has_request = true;
  view_.handle = issued.value();
  view_.actor = actor;
  view_.destination = destination;
  view_.landing = destination;
  view_.last_rejection.clear();
  refresh_status();
  return ok_status();
}

Status MinimapTeleportController::click_at_world(
    double world_x, double world_z, world::WorldObjectId player_actor,
    world::WorldObjectId selected_actor) {
  if (service_ == nullptr) {
    view_.last_rejection = "no teleport service attached";
    return make_error(ErrorCode::Unavailable, view_.last_rejection);
  }
  if (!std::isfinite(world_x) || !std::isfinite(world_z)) {
    view_.last_rejection = "click destination is not finite";
    return make_error(ErrorCode::InvalidArgument, view_.last_rejection);
  }
  const world::WorldObjectId actor =
      target_ == MinimapTeleportTarget::Player ? player_actor : selected_actor;
  if (!actor.valid()) {
    view_.last_rejection = target_ == MinimapTeleportTarget::Player
                               ? "no player actor attached"
                               : "no selected actor attached";
    return make_error(ErrorCode::NotFound, view_.last_rejection);
  }
  const world::WorldObject* object =
      instance_ != nullptr ? instance_->find_object(actor) : nullptr;
  if (object == nullptr) {
    view_.last_rejection = "target actor not found in world instance";
    return make_error(ErrorCode::NotFound, view_.last_rejection);
  }

  // Repeat click for the same Actor: cancel its active request
  // first (synchronous protection release frees the Actor slot),
  // then resend. The service's AlreadyExists rejection is the
  // backstop, never the primary path. An active request for a
  // different Actor is left alone (service concurrency is
  // per-Actor); capacity rules may still reject the new one.
  std::string action;
  refresh_status();
  if (view_.active && view_.actor == actor) {
    const world::TeleportHandle previous = view_.handle;
    Status cancelled = service_->cancel(previous);
    if (cancelled) {
      action = "cancelled " + handle_text(previous) + " (repeat click), ";
    } else {
      action = "previous " + handle_text(previous) + " already terminal, ";
    }
  } else if (view_.active) {
    action = "previous " + handle_text(view_.handle) +
             " (other actor) still active, ";
  }

  const world::WorldPosition destination{world_x, object->position.y, world_z};
  Status issued = issue_request(actor, destination);
  if (issued) {
    view_.last_action = action + "issued " + handle_text(view_.handle);
  } else {
    view_.last_action = action + "request rejected";
  }
  return issued;
}

Status MinimapTeleportController::click_at_map_pixel(
    const MinimapView& view, float px, float py,
    world::WorldObjectId player_actor, world::WorldObjectId selected_actor) {
  const world::WorldPosition world_pos = view.map_to_world(px, py);
  return click_at_world(world_pos.x, world_pos.z, player_actor, selected_actor);
}

Status MinimapTeleportController::cancel_active() {
  if (service_ == nullptr) {
    view_.last_rejection = "no teleport service attached";
    return make_error(ErrorCode::Unavailable, view_.last_rejection);
  }
  refresh_status();
  if (!view_.active) {
    view_.last_rejection = "no active teleport request to cancel";
    return make_error(ErrorCode::InvalidArgument, view_.last_rejection);
  }
  Status cancelled = service_->cancel(view_.handle);
  if (cancelled) {
    view_.last_action = "cancelled " + handle_text(view_.handle) + " (user)";
  } else {
    view_.last_rejection = cancelled.error().message;
  }
  refresh_status();
  return cancelled;
}

void MinimapTeleportController::refresh_status() {
  view_.service_attached = service_ != nullptr;
  if (service_ == nullptr || !view_.has_request) {
    view_.active = false;
    if (!view_.has_request) view_.state_text = "none";
    return;
  }
  // Drain events so the queue stays bounded; the polled status
  // is the presentation authority.
  view_.events_seen += service_->drain_events().size();

  auto status = service_->poll(view_.handle);
  if (!status) {
    view_.active = false;
    view_.last_rejection = status.error().message;
    return;
  }
  const world::TeleportStatus& s = status.value();
  view_.state = s.state;
  view_.reason = s.reason;
  view_.active = !world::is_terminal(s.state);
  view_.actor = s.actor;
  view_.destination = s.destination;
  view_.landing = s.landing;
  view_.pending_chunks = s.pending_chunks;
  view_.landing_grade = s.landing_grade;
  view_.footprint_source = s.footprint_source;
  view_.footprint_radius_m = s.footprint_radius_m;
  view_.waited_sim_seconds = s.waited_sim_seconds;
  view_.state_text = teleport_state_name(s.state);
  view_.grade_text = world::to_string(s.landing_grade);
  view_.detail = s.detail;
  if (s.state == world::TeleportState::Failed) {
    view_.reason_text = teleport_reason_name(s.reason);
  } else if (s.state == world::TeleportState::Cancelled) {
    view_.reason_text = s.reason == world::TeleportFailReason::ActorDestroyed
                            ? "actor_destroyed"
                            : "cancelled_by_caller";
  } else {
    view_.reason_text.clear();
  }
}

std::optional<world::WorldPosition> MinimapTeleportController::destination_marker()
    const {
  if (!view_.has_request) return std::nullopt;
  if (view_.state == world::TeleportState::Completed) return view_.landing;
  // Phase D layer-isolation finding: a failed or cancelled
  // request must not leave a stale destination marker on the
  // map (the marker layer would otherwise claim a destination
  // the transaction no longer holds).
  if (view_.state == world::TeleportState::Failed ||
      view_.state == world::TeleportState::Cancelled) {
    return std::nullopt;
  }
  return view_.destination;
}

}  // namespace wf::editor
