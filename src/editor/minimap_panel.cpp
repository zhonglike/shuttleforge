// WEFTFORGE editor: Debug Minimap panel (WF-EDITOR-001
// Phase A+B+C).
//
// UI-layer only: draws into the editor ImGui draw list; the world
// viewport image never contains minimap pixels. Phase A/B read
// partition/actor state through build_minimap_snapshot; Phase C
// adds click-to-teleport strictly through MinimapTeleportController
// -> TeleportService::request (no position writes, no partition
// mutation, no physics access in this file). Audited by
// tools/check_minimap_readonly.py (CTest minimap_readonly_audit).

#include <algorithm>

#include "imgui.h"
#include "weftforge/editor/editor_app.h"

namespace wf::editor {

void EditorApp::build_minimap_panel() {
  probe_.minimap_visible = true;
  ImGui::SetNextWindowSize(ImVec2(460.0f * last_dpi_, 740.0f * last_dpi_),
                           ImGuiCond_FirstUseEver);
  if (!ImGui::Begin("Debug Minimap", &minimap_visible_)) {
    probe_.minimap_canvas = UiRect{};
    probe_.minimap_window = UiRect{};
    ImGui::End();
    return;
  }
  {
    const ImVec2 pos = ImGui::GetWindowPos();
    probe_.minimap_window =
        UiRect{pos.x, pos.y, ImGui::GetWindowWidth(), ImGui::GetWindowHeight(), true};
  }
  if (minimap_partition_ == nullptr) {
    ImGui::TextDisabled("(no world partition attached)");
    ImGui::TextDisabled("Attach a live WorldPartition to inspect streaming state.");
    probe_.minimap_canvas = UiRect{};
    ImGui::End();
    return;
  }

  const ImVec2 avail = ImGui::GetContentRegionAvail();
  const float canvas_h = std::max(avail.y - 310.0f * last_dpi_, 120.0f);
  const ImVec2 canvas_size(std::max(avail.x, 64.0f), canvas_h);
  minimap_view_.width_px = canvas_size.x;
  minimap_view_.height_px = canvas_size.y;
  std::vector<MinimapActorRef> actor_refs;
  if (minimap_instance_ != nullptr) {
    if (minimap_player_actor_.valid()) {
      actor_refs.push_back(
          MinimapActorRef{minimap_instance_, minimap_player_actor_, true, false});
    }
    if (minimap_selected_actor_.valid()) {
      actor_refs.push_back(MinimapActorRef{minimap_instance_,
                                           minimap_selected_actor_, false, true});
    }
  }
  minimap_snapshot_ =
      build_minimap_snapshot(*minimap_partition_, minimap_view_, actor_refs);

  const ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
  ImGui::InvisibleButton("##minimap_canvas", canvas_size);
  probe_.minimap_canvas =
      UiRect{canvas_pos.x, canvas_pos.y, canvas_size.x, canvas_size.y, true};
  const bool hovered = ImGui::IsItemHovered();
  if (hovered) {
    const ImVec2 mouse = ImGui::GetIO().MousePos;
    const float rel_x = mouse.x - canvas_pos.x;
    const float rel_y = mouse.y - canvas_pos.y;
    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
      minimap_press_active_ = true;
      minimap_press_x_ = rel_x;
      minimap_press_y_ = rel_y;
    }
    if (ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
      const ImVec2 delta = ImGui::GetMouseDragDelta(ImGuiMouseButton_Left);
      minimap_view_.pan_pixels(delta.x, delta.y);
      ImGui::ResetMouseDragDelta(ImGuiMouseButton_Left);
    }
    if (ImGui::IsMouseReleased(ImGuiMouseButton_Left) && minimap_press_active_) {
      const float dx = rel_x - minimap_press_x_;
      const float dy = rel_y - minimap_press_y_;
      minimap_press_active_ = false;
      // Release within 4 px of the press is a click (Phase C
      // teleport); beyond that the gesture was a pan drag.
      if (dx * dx + dy * dy <= 16.0f) {
        (void)minimap_teleport_.click_at_map_pixel(
            minimap_view_, rel_x, rel_y, minimap_player_actor_,
            minimap_selected_actor_);
      }
    }
    const float wheel = ImGui::GetIO().MouseWheel;
    if (wheel != 0.0f) {
      minimap_view_.zoom_at(rel_x, rel_y, wheel > 0.0f ? 1.15f : (1.0f / 1.15f));
    }
  } else if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
    minimap_press_active_ = false;
  }
  minimap_teleport_.refresh_status();

  ImDrawList* draw = ImGui::GetWindowDrawList();
  const ImVec2 canvas_max(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y);
  draw->AddRectFilled(canvas_pos, canvas_max, IM_COL32(10, 12, 16, 255));
  draw->PushClipRect(canvas_pos, canvas_max, true);
  for (const MinimapCell& cell : minimap_snapshot_.cells) {
    float x0, y0, x1, y1;
    minimap_view_.chunk_rect_px(cell.coord, x0, y0, x1, y1);
    const MinimapColor color = chunk_state_color(cell.state);
    const ImU32 fill = ImGui::ColorConvertFloat4ToU32(
        ImVec4(color.r, color.g, color.b, color.a));
    draw->AddRectFilled(ImVec2(canvas_pos.x + x0, canvas_pos.y + y0),
                        ImVec2(canvas_pos.x + x1, canvas_pos.y + y1), fill);
    draw->AddRect(ImVec2(canvas_pos.x + x0, canvas_pos.y + y0),
                  ImVec2(canvas_pos.x + x1, canvas_pos.y + y1),
                  IM_COL32(0, 0, 0, 160));
  }
  for (const MinimapCenterMark& mark : minimap_snapshot_.centers) {
    float cx, cy;
    minimap_view_.world_to_map(mark.position, cx, cy);
    const ImVec2 center_px(canvas_pos.x + cx, canvas_pos.y + cy);
    const float radius_px =
        static_cast<float>(mark.radius_m * minimap_view_.pixels_per_meter);
    const MinimapColor color = load_center_color(mark.kind);
    const ImU32 col =
        ImGui::ColorConvertFloat4ToU32(ImVec4(color.r, color.g, color.b, 1.0f));
    draw->AddCircle(center_px, radius_px, col, 48, 1.5f);
    draw->AddCircleFilled(center_px, 3.0f, col);
  }
  // Marker layer (Phase B): player = cyan diamond + "P"; selected
  // = magenta ring + "S". Drawn above the state layer and center
  // marks; never alters cell colors.
  for (const MinimapActorMark& mark : minimap_snapshot_.actors) {
    float ax, ay;
    minimap_view_.world_to_map(mark.position, ax, ay);
    const ImVec2 p(canvas_pos.x + ax, canvas_pos.y + ay);
    if (p.x < canvas_pos.x || p.y < canvas_pos.y || p.x > canvas_max.x ||
        p.y > canvas_max.y) {
      continue;
    }
    if (mark.selected) {
      const MinimapColor c = minimap_selected_color();
      const ImU32 col =
          ImGui::ColorConvertFloat4ToU32(ImVec4(c.r, c.g, c.b, 1.0f));
      draw->AddCircle(p, 9.0f, col, 24, 2.0f);
      draw->AddText(ImVec2(p.x + 11.0f, p.y - 14.0f), col, "S");
    }
    if (mark.player) {
      const MinimapColor c = minimap_player_color();
      const ImU32 col =
          ImGui::ColorConvertFloat4ToU32(ImVec4(c.r, c.g, c.b, 1.0f));
      const ImVec2 diamond[4] = {ImVec2(p.x, p.y - 7.0f), ImVec2(p.x + 7.0f, p.y),
                                 ImVec2(p.x, p.y + 7.0f), ImVec2(p.x - 7.0f, p.y)};
      draw->AddConvexPolyFilled(diamond, 4, col);
      draw->AddText(ImVec2(p.x + 9.0f, p.y + 2.0f), col, "P");
    }
  }
  // Destination marker (Phase C): amber ring + cross at the
  // requested destination while active, at the actual landing
  // after commit. Controller state only; never alters cells.
  if (const auto marker = minimap_teleport_.destination_marker()) {
    float mx, my;
    minimap_view_.world_to_map(marker.value(), mx, my);
    const ImVec2 p(canvas_pos.x + mx, canvas_pos.y + my);
    if (p.x >= canvas_pos.x && p.y >= canvas_pos.y && p.x <= canvas_max.x &&
        p.y <= canvas_max.y) {
      const MinimapColor c = minimap_destination_color();
      const ImU32 col =
          ImGui::ColorConvertFloat4ToU32(ImVec4(c.r, c.g, c.b, 1.0f));
      draw->AddCircle(p, 8.0f, col, 24, 2.0f);
      draw->AddLine(ImVec2(p.x - 11.0f, p.y), ImVec2(p.x + 11.0f, p.y), col, 2.0f);
      draw->AddLine(ImVec2(p.x, p.y - 11.0f), ImVec2(p.x, p.y + 11.0f), col, 2.0f);
    }
  }
  draw->PopClipRect();
  draw->AddRect(canvas_pos, canvas_max, IM_COL32(90, 95, 105, 255));

  ImGui::Text("center (%.0f, %.0f)  scale %.3f px/m  chunks %zu",
              minimap_view_.center_x, minimap_view_.center_z,
              minimap_view_.pixels_per_meter, minimap_snapshot_.cells.size());
  const auto legend = [](world::ChunkState state, std::size_t count) {
    const MinimapColor c = chunk_state_color(state);
    ImGui::TextColored(ImVec4(c.r, c.g, c.b, 1.0f), "%s: %zu",
                       chunk_state_name(state), count);
    ImGui::SameLine();
  };
  legend(world::ChunkState::Loaded, minimap_snapshot_.count_loaded);
  legend(world::ChunkState::Loading, minimap_snapshot_.count_loading);
  legend(world::ChunkState::Unloaded, minimap_snapshot_.count_unloaded);
  legend(world::ChunkState::Unloading, minimap_snapshot_.count_unloading);
  const MinimapColor failed = chunk_state_color(world::ChunkState::Failed);
  ImGui::TextColored(ImVec4(failed.r, failed.g, failed.b, 1.0f), "failed: %zu",
                     minimap_snapshot_.count_failed);
  for (const MinimapCenterMark& mark : minimap_snapshot_.centers) {
    const MinimapColor c = load_center_color(mark.kind);
    ImGui::TextColored(ImVec4(c.r, c.g, c.b, 1.0f),
                       "center %llu r=%.0fm demanded=%zu loaded=%zu%s",
                       static_cast<unsigned long long>(mark.id), mark.radius_m,
                       mark.demanded_chunks, mark.loaded_chunks,
                       mark.enabled ? "" : " (disabled)");
  }
  if (minimap_instance_ != nullptr) {
    const auto actor_line = [&](const char* role, world::WorldObjectId id) {
      if (!id.valid()) {
        ImGui::Text("%s: (none)", role);
        return;
      }
      const world::WorldObject* object = minimap_instance_->find_object(id);
      const std::string full_id = id.to_string();
      const std::string short_id =
          full_id.size() > 8 ? "..." + full_id.substr(full_id.size() - 8) : full_id;
      if (object == nullptr) {
        ImGui::Text("%s actor %s @ %s#%llu: missing", role, short_id.c_str(),
                    minimap_instance_->world_name().c_str(),
                    static_cast<unsigned long long>(minimap_instance_->salt()));
        return;
      }
      ImGui::Text("%s actor %s @ %s#%llu pos(%.0f,%.0f)", role, short_id.c_str(),
                  minimap_instance_->world_name().c_str(),
                  static_cast<unsigned long long>(minimap_instance_->salt()),
                  object->position.x, object->position.z);
    };
    actor_line("player", minimap_player_actor_);
    actor_line("selected", minimap_selected_actor_);
  }
  // --- Click-teleport status (Phase C) -------------------------------
  ImGui::Separator();
  const MinimapTeleportStatusView& tp = minimap_teleport_.status_view();
  if (!tp.service_attached) {
    ImGui::TextDisabled("(teleport service not attached)");
  } else {
    ImGui::Text("teleport target:");
    ImGui::SameLine();
    if (ImGui::RadioButton("player",
                           minimap_teleport_.target() ==
                               MinimapTeleportTarget::Player)) {
      minimap_teleport_.set_target(MinimapTeleportTarget::Player);
    }
    ImGui::SameLine();
    if (ImGui::RadioButton("selected",
                           minimap_teleport_.target() ==
                               MinimapTeleportTarget::Selected)) {
      minimap_teleport_.set_target(MinimapTeleportTarget::Selected);
    }
    ImGui::Text("landing policy:");
    ImGui::SameLine();
    const auto policy_radio = [&](const char* label,
                                  world::LandingPolicyKind policy) {
      if (ImGui::RadioButton(label, minimap_teleport_.landing_policy() == policy)) {
        minimap_teleport_.set_landing_policy(
            policy, minimap_teleport_.ground_only_satisfies());
      }
      ImGui::SameLine();
    };
    policy_radio("find", world::LandingPolicyKind::FindSafeLanding);
    policy_radio("reject", world::LandingPolicyKind::RejectIfUnsafe);
    policy_radio("risk", world::LandingPolicyKind::CallerAcceptsRisk);
    ImGui::NewLine();
    bool ground_only = minimap_teleport_.ground_only_satisfies();
    if (ImGui::Checkbox("ground-only satisfies reject", &ground_only)) {
      minimap_teleport_.set_landing_policy(minimap_teleport_.landing_policy(),
                                           ground_only);
    }

    if (!tp.has_request) {
      ImGui::Text("teleport: (no request; click the map)");
    } else {
      ImGui::Text("teleport #%llu: %s",
                  static_cast<unsigned long long>(tp.handle.id),
                  tp.state_text.c_str());
      if (tp.state == world::TeleportState::WaitingForStreaming ||
          tp.state == world::TeleportState::PreparingDestination) {
        ImGui::Text("  pending chunks: %zu  waited: %.1fs (sim)",
                    tp.pending_chunks, tp.waited_sim_seconds);
      }
      if (tp.state == world::TeleportState::Failed) {
        ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "  failed: %s",
                           tp.reason_text.c_str());
      } else if (tp.state == world::TeleportState::Cancelled) {
        ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1.0f), "  cancelled: %s",
                           tp.reason_text.c_str());
      } else if (tp.state == world::TeleportState::Completed) {
        ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.5f, 1.0f),
                           "  completed at (%.0f, %.0f)", tp.landing.x,
                           tp.landing.z);
      }
      // Landing grade uses the service's honest name; GroundOnly
      // is never presented as safe or physics-validated.
      ImGui::Text("  landing grade: %s  footprint: %s r=%.2fm",
                  tp.grade_text.c_str(),
                  world::to_string(tp.footprint_source), tp.footprint_radius_m);
      if (!tp.detail.empty()) {
        ImGui::TextWrapped("  %s", tp.detail.c_str());
      }
      if (tp.active && ImGui::Button("Cancel teleport")) {
        (void)minimap_teleport_.cancel_active();
      }
    }
    if (!tp.last_action.empty()) {
      ImGui::TextDisabled("%s", tp.last_action.c_str());
    }
    if (!tp.last_rejection.empty()) {
      ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.5f, 1.0f), "rejected: %s",
                         tp.last_rejection.c_str());
    }
  }
  ImGui::TextDisabled("drag: pan   wheel: zoom   click: teleport (formal API)");
  ImGui::End();
}

}  // namespace wf::editor
