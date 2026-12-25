// WEFTFORGE editor: Physics Observatory panel UI
// (WF-M5-009 P2).
//
// Partitioned panels (never one giant panel): Overview /
// Stages / Contacts & Islands / History / Memory / Cook /
// Regions / Persistence / Anomalies / Debug View. All data
// comes from PhysicsPanelModel's cached snapshot + debug frame
// (public snapshot API only; no physics pointers are read here
// beyond the model's const views). Debug visualization draws
// into ImGui draw lists: a top-down canvas in the Debug View
// tab and an optional projected overlay in the 3D viewport —
// the render pipeline is untouched.

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>

#include "imgui.h"
#include "weftforge/editor/editor_app.h"

namespace wf::editor {
namespace {

using namespace physics;

const char* region_state_name(int ordinal) {
  switch (ordinal) {
    case 0: return "StaticPending";
    case 1: return "Active";
    case 2: return "Quiescent";
    case 3: return "Unloading";
    default: return "Unknown";
  }
}

const char* body_type_name(BodyType type) {
  switch (type) {
    case BodyType::Static: return "Static";
    case BodyType::Dynamic: return "Dynamic";
    case BodyType::Kinematic: return "Kinematic";
  }
  return "Unknown";
}

const char* deferral_category_name(int ordinal) {
  switch (ordinal) {
    case 0: return "ActiveRegions";
    case 1: return "BodiesTotal";
    case 2: return "BodiesPerRegion";
    default: return "n/a";
  }
}

ImU32 island_color(std::uint32_t island_index, bool sleeping) {
  if (sleeping) return IM_COL32(90, 110, 160, 200);
  static constexpr ImU32 kPalette[8] = {
      IM_COL32(230, 90, 70, 220),  IM_COL32(80, 200, 90, 220),
      IM_COL32(70, 140, 240, 220), IM_COL32(230, 190, 60, 220),
      IM_COL32(190, 90, 220, 220), IM_COL32(60, 210, 200, 220),
      IM_COL32(240, 140, 60, 220), IM_COL32(160, 220, 90, 220)};
  return kPalette[island_index % 8];
}

void kv(const char* label, const char* fmt, ...) {
  char buffer[256];
  va_list args;
  va_start(args, fmt);
  std::vsnprintf(buffer, sizeof(buffer), fmt, args);
  va_end(args);
  ImGui::TextUnformatted(label);
  ImGui::SameLine(220.0f);
  ImGui::TextUnformatted(buffer);
}

void tab_overview(const PhysicsSnapshot& snap) {
  const PhysicsStepRecord& cur = snap.current;
  kv("Level", "%s", to_string(snap.level));
  kv("Step", "%llu (window %zu steps, %llu overwrites)",
     static_cast<unsigned long long>(snap.step_index), snap.window_steps,
     static_cast<unsigned long long>(snap.ring_overwrites));
  kv("Step P50/P95/P99", "%.3f / %.3f / %.3f ms",
     snap.stages[static_cast<std::size_t>(PhysicsStage::StepTotal)].p50,
     snap.stages[static_cast<std::size_t>(PhysicsStage::StepTotal)].p95,
     snap.stages[static_cast<std::size_t>(PhysicsStage::StepTotal)].p99);
  kv("Bodies", "%u total, %u awake, %u sleeping, %u kinematic, %u static",
     cur.bodies_total, cur.bodies_awake, cur.bodies_sleeping, cur.bodies_kinematic,
     cur.bodies_static);
  kv("Islands", "%u (largest %u, sleeping %u)", cur.islands, cur.largest_island,
     cur.sleeping_islands);
  kv("Contacts", "%llu manifolds, %llu points, %llu constraints",
     static_cast<unsigned long long>(cur.manifolds),
     static_cast<unsigned long long>(cur.contact_points),
     static_cast<unsigned long long>(cur.constraints));
  kv("Regions", "%zu present, %zu active, %zu static-pending, %zu quiescent",
     snap.regions.regions_present, snap.regions.regions_active,
     snap.regions.regions_static_pending, snap.regions.regions_quiescent);
  kv("Memory", "%llu B in-use, %llu B evictable",
     static_cast<unsigned long long>(snap.memory.total_in_use),
     static_cast<unsigned long long>(snap.memory.total_evictable));
  std::uint64_t anomaly_total = 0;
  for (std::size_t i = 0; i < kAnomalyKindCount; ++i) anomaly_total += snap.anomalies.counts[i];
  kv("Anomalies", "%llu total, %llu events emitted, %llu lost (ring)",
     static_cast<unsigned long long>(anomaly_total),
     static_cast<unsigned long long>(snap.anomalies.events_emitted),
     static_cast<unsigned long long>(snap.anomalies.events_dropped_overflow));
  kv("Cooks", "%llu total, %zu cooking now (peak %zu)",
     static_cast<unsigned long long>(snap.cook.total_cooks), snap.cook.cooking_now,
     snap.cook.cooking_peak);
  kv("Saves/loads", "%llu saves, %llu loads, last save %.2f ms, last load %.2f ms",
     static_cast<unsigned long long>(snap.persistence.saves),
     static_cast<unsigned long long>(snap.persistence.loads), snap.persistence.last_save_ms,
     snap.persistence.last_load_ms);
  kv("Percentile compute", "%.3f ms (on-demand, outside step)", snap.percentile_compute_ms);
}

void tab_stages(const PhysicsSnapshot& snap, const PhysicsPanelModel& model) {
  if (ImGui::BeginTable("stages", 7, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn("Stage");
    ImGui::TableSetupColumn("Current ms");
    ImGui::TableSetupColumn("Mean");
    ImGui::TableSetupColumn("P50");
    ImGui::TableSetupColumn("P95");
    ImGui::TableSetupColumn("P99");
    ImGui::TableSetupColumn("Max");
    ImGui::TableHeadersRow();
    for (std::size_t i = 0; i < kPhysicsStageCount; ++i) {
      const StagePercentiles& stage = snap.stages[i];
      ImGui::TableNextRow();
      ImGui::TableNextColumn();
      ImGui::TextUnformatted(to_string(static_cast<PhysicsStage>(i)));
      ImGui::TableNextColumn();
      ImGui::Text("%.3f", snap.current.stage_ms[i]);
      ImGui::TableNextColumn();
      ImGui::Text("%.3f", stage.mean);
      ImGui::TableNextColumn();
      ImGui::Text("%.3f", stage.p50);
      ImGui::TableNextColumn();
      ImGui::Text("%.3f", stage.p95);
      ImGui::TableNextColumn();
      ImGui::Text("%.3f", stage.p99);
      ImGui::TableNextColumn();
      ImGui::Text("%.3f", stage.max);
    }
    ImGui::EndTable();
  }
  ImGui::Separator();
  ImGui::TextUnformatted("Solver iterations actually used (window)");
  const IterationStats iterations = model.iteration_stats();
  kv("Velocity iterations", "mean %.2f, max %u (%zu samples)", iterations.velocity_mean,
     iterations.velocity_max, iterations.samples);
  kv("Position iterations", "mean %.2f, max %u", iterations.position_mean,
     iterations.position_max);
  kv("Substeps max", "%u", iterations.substeps_max);
  kv("Current step", "velocity %u, position %u, substeps %u",
     snap.current.velocity_iterations_used, snap.current.position_iterations_used,
     snap.current.substeps_used);
  ImGui::Separator();
  ImGui::TextUnformatted("Region-sync & character stages (window P50)");
  kv("RegionSync P50", "%.3f ms",
     snap.stages[static_cast<std::size_t>(PhysicsStage::RegionSync)].p50);
  kv("Character P50", "%.3f ms",
     snap.stages[static_cast<std::size_t>(PhysicsStage::Character)].p50);
}

void tab_contacts_islands(const PhysicsSnapshot& snap,
                          const PhysicsDebugFrame* frame) {
  const PhysicsStepRecord& cur = snap.current;
  ImGui::TextUnformatted("Broadphase funnel (current step)");
  kv("Candidate pairs", "raw %llu, eligible %llu, emitted %llu",
     static_cast<unsigned long long>(cur.candidate_pairs_raw),
     static_cast<unsigned long long>(cur.candidate_pairs_eligible),
     static_cast<unsigned long long>(cur.candidate_pairs_emitted));
  kv("False positives", "%llu (rate %.3f)",
     static_cast<unsigned long long>(cur.false_positive_pairs), cur.false_positive_rate());
  ImGui::Separator();
  ImGui::TextUnformatted("Narrowphase & solver (current step)");
  kv("Manifolds/points", "%llu / %llu",
     static_cast<unsigned long long>(cur.manifolds),
     static_cast<unsigned long long>(cur.contact_points));
  kv("Constraints", "%llu (solved points %llu, dormant skipped %llu, duplicate skipped %llu)",
     static_cast<unsigned long long>(cur.constraints),
     static_cast<unsigned long long>(cur.points_solved),
     static_cast<unsigned long long>(cur.dormant_points_skipped),
     static_cast<unsigned long long>(cur.duplicate_points_skipped));
  kv("Warm start", "hits %llu, misses %llu (rate %.3f)",
     static_cast<unsigned long long>(cur.warm_start_hits),
     static_cast<unsigned long long>(cur.warm_start_misses), cur.warm_hit_rate());
  kv("Wakes/sleeps (step)", "%llu / %llu", static_cast<unsigned long long>(cur.wakes),
     static_cast<unsigned long long>(cur.sleeps));
  ImGui::Separator();
  ImGui::TextUnformatted("Islands (current step)");
  kv("Count", "%u (largest %u, sleeping %u)", cur.islands, cur.largest_island,
     cur.sleeping_islands);
  kv("Size histogram", "1:%u  2-4:%u  5-16:%u  17-64:%u  65+:%u",
     cur.island_histogram[0], cur.island_histogram[1], cur.island_histogram[2],
     cur.island_histogram[3], cur.island_histogram[4]);
  if (frame != nullptr && !frame->islands.empty()) {
    ImGui::Separator();
    ImGui::TextUnformatted("Island bounds (debug frame)");
    if (ImGui::BeginTable("islands", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
      ImGui::TableSetupColumn("Island");
      ImGui::TableSetupColumn("Members");
      ImGui::TableSetupColumn("Sleeping");
      ImGui::TableSetupColumn("Bounds (m)");
      ImGui::TableHeadersRow();
      for (const DebugIsland& island : frame->islands) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::Text("%u", island.island_index);
        ImGui::TableNextColumn();
        ImGui::Text("%zu", island.member_count);
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(island.sleeping ? "yes" : "no");
        ImGui::TableNextColumn();
        ImGui::Text("[%.1f,%.1f,%.1f]-[%.1f,%.1f,%.1f]", island.aabb_min.x, island.aabb_min.y,
                    island.aabb_min.z, island.aabb_max.x, island.aabb_max.y, island.aabb_max.z);
      }
      ImGui::EndTable();
    }
  }
}

void tab_history(const PhysicsSnapshot& snap, const PhysicsPanelModel& model) {
  ImGui::Text("Window: steps %llu..%llu (%zu samples, nearest-rank percentiles)",
              static_cast<unsigned long long>(snap.window_first_step),
              static_cast<unsigned long long>(snap.window_last_step), snap.window_steps);
  const PhysicsStage plotted[] = {PhysicsStage::StepTotal, PhysicsStage::VelocitySolve,
                                  PhysicsStage::Narrowphase, PhysicsStage::Broadphase,
                                  PhysicsStage::ManifoldBuild, PhysicsStage::RegionSync,
                                  PhysicsStage::Character};
  for (PhysicsStage stage : plotted) {
    const std::vector<float> series = model.stage_series(stage);
    if (series.empty()) continue;
    const StagePercentiles& pct = snap.stages[static_cast<std::size_t>(stage)];
    char overlay[128];
    std::snprintf(overlay, sizeof(overlay), "P50 %.2f  P95 %.2f  P99 %.2f ms", pct.p50,
                  pct.p95, pct.p99);
    ImGui::PlotLines(to_string(stage), series.data(), static_cast<int>(series.size()), 0,
                     overlay, 0.0f, static_cast<float>(pct.max * 1.1 + 0.001),
                     ImVec2(0.0f, 60.0f));
  }
}

void tab_memory(const PhysicsSnapshot& snap) {
  if (ImGui::BeginTable("memory", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn("Category");
    ImGui::TableSetupColumn("In-use B");
    ImGui::TableSetupColumn("Evictable B");
    ImGui::TableSetupColumn("Exact");
    ImGui::TableHeadersRow();
    for (std::size_t i = 0; i < kMemoryCategoryCount; ++i) {
      const MemoryCategoryBytes& bytes = snap.memory.categories[i];
      ImGui::TableNextRow();
      ImGui::TableNextColumn();
      ImGui::TextUnformatted(to_string(static_cast<MemoryCategory>(i)));
      ImGui::TableNextColumn();
      ImGui::Text("%llu", static_cast<unsigned long long>(bytes.in_use));
      ImGui::TableNextColumn();
      ImGui::Text("%llu", static_cast<unsigned long long>(bytes.evictable));
      ImGui::TableNextColumn();
      ImGui::TextUnformatted(bytes.exact ? "yes" : "declared-scope");
    }
    ImGui::EndTable();
  }
  kv("Totals", "in-use %llu B, evictable %llu B, exact-accounted %llu B",
     static_cast<unsigned long long>(snap.memory.total_in_use),
     static_cast<unsigned long long>(snap.memory.total_evictable),
     static_cast<unsigned long long>(snap.memory.accounted_exact_total));
  ImGui::TextDisabled(
      "Scope: C++ requested bytes (008 S21 scope); allocator-internal overhead %s.",
      snap.memory.allocator_overhead_tracked ? "tracked" : "excluded and disclosed");
}

void tab_cook(const PhysicsSnapshot& snap) {
  kv("Cooking now", "%zu (peak %zu)", snap.cook.cooking_now, snap.cook.cooking_peak);
  if (ImGui::BeginTable("cook", 8, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn("Kind");
    ImGui::TableSetupColumn("Cooks");
    ImGui::TableSetupColumn("Recooks");
    ImGui::TableSetupColumn("Failed");
    ImGui::TableSetupColumn("Cancelled");
    ImGui::TableSetupColumn("Mean cook ms");
    ImGui::TableSetupColumn("Max ms");
    ImGui::TableSetupColumn("Queue mean ms");
    ImGui::TableHeadersRow();
    for (std::size_t kind = 0; kind < 8; ++kind) {
      const CookKindStats& stats = snap.cook.by_kind[kind];
      ImGui::TableNextRow();
      ImGui::TableNextColumn();
      ImGui::TextUnformatted(to_string(static_cast<ShapeKind>(kind)));
      ImGui::TableNextColumn();
      ImGui::Text("%llu", static_cast<unsigned long long>(stats.cooks));
      ImGui::TableNextColumn();
      ImGui::Text("%llu", static_cast<unsigned long long>(stats.recooks));
      ImGui::TableNextColumn();
      ImGui::Text("%llu", static_cast<unsigned long long>(stats.cooks_failed));
      ImGui::TableNextColumn();
      ImGui::Text("%llu", static_cast<unsigned long long>(stats.cooks_cancelled));
      ImGui::TableNextColumn();
      ImGui::Text("%.3f", stats.cooks > 0
                               ? stats.total_cook_ms / static_cast<double>(stats.cooks)
                               : 0.0);
      ImGui::TableNextColumn();
      ImGui::Text("%.3f", stats.max_cook_ms);
      ImGui::TableNextColumn();
      ImGui::Text("%.3f", stats.queue_samples > 0
                               ? stats.total_queue_ms / static_cast<double>(stats.queue_samples)
                               : 0.0);
    }
    ImGui::EndTable();
  }
  ImGui::TextDisabled("Scale buckets [0,16) [16,256) [256,4096) [4096,65536) [65536,inf):");
  for (std::size_t kind = 0; kind < 8; ++kind) {
    const CookKindStats& stats = snap.cook.by_kind[kind];
    if (stats.cooks == 0) continue;
    ImGui::Text("%s: %llu / %llu / %llu / %llu / %llu", to_string(static_cast<ShapeKind>(kind)),
                static_cast<unsigned long long>(stats.buckets[0].cooks),
                static_cast<unsigned long long>(stats.buckets[1].cooks),
                static_cast<unsigned long long>(stats.buckets[2].cooks),
                static_cast<unsigned long long>(stats.buckets[3].cooks),
                static_cast<unsigned long long>(stats.buckets[4].cooks));
  }
}

void tab_regions(const PhysicsSnapshot& snap) {
  const RegionObservability& regions = snap.regions;
  kv("Regions", "%zu present, %zu active, %zu static-pending, %zu quiescent, %zu deferred now",
     regions.regions_present, regions.regions_active, regions.regions_static_pending,
     regions.regions_quiescent, regions.regions_deferred_now);
  kv("Activations/deferrals", "%llu / %llu (unload-blocked %llu)",
     static_cast<unsigned long long>(regions.activations_total),
     static_cast<unsigned long long>(regions.deferrals_total),
     static_cast<unsigned long long>(regions.unload_blocked_total));
  kv("Activation wait", "mean %.2f ms, P95 %.2f ms, max %.2f ms (%llu samples)",
     regions.activation_wait_mean_ms, regions.activation_wait_p95_ms,
     regions.activation_wait_max_ms,
     static_cast<unsigned long long>(regions.activation_wait_samples));
  kv("StaticPending residency", "mean %.2f ms, max %.2f ms (%llu samples)",
     regions.static_pending_mean_ms, regions.static_pending_max_ms,
     static_cast<unsigned long long>(regions.static_pending_samples));
  kv("Longest current deferral", "%.2f ms", regions.longest_current_deferral_ms);
  kv("Captures/restores", "%llu / %llu",
     static_cast<unsigned long long>(regions.captures_total),
     static_cast<unsigned long long>(regions.restores_total));
  ImGui::Separator();
  ImGui::TextUnformatted("Per-region wait explanation (demand -> outcome)");
  if (snap.region_wait_evictions > 0) {
    ImGui::TextDisabled("%llu completed wait records evicted (capacity %zu)",
                        static_cast<unsigned long long>(snap.region_wait_evictions),
                        kRegionWaitRecordCapacity);
  }
  if (ImGui::BeginTable("region_waits", 7,
                        ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY,
                        ImVec2(0.0f, 240.0f))) {
    ImGui::TableSetupColumn("Chunk");
    ImGui::TableSetupColumn("Outcome");
    ImGui::TableSetupColumn("Demand step");
    ImGui::TableSetupColumn("Wait steps");
    ImGui::TableSetupColumn("StaticPending steps");
    ImGui::TableSetupColumn("Deferrals");
    ImGui::TableSetupColumn("Last deferral reason");
    ImGui::TableHeadersRow();
    for (const RegionWaitRecord& record : snap.region_waits) {
      ImGui::TableNextRow();
      ImGui::TableNextColumn();
      ImGui::Text("%d,%d", record.coord.cx, record.coord.cz);
      ImGui::TableNextColumn();
      ImGui::TextUnformatted(to_string(record.outcome));
      ImGui::TableNextColumn();
      ImGui::Text("%llu", static_cast<unsigned long long>(record.demand_step));
      ImGui::TableNextColumn();
      ImGui::Text("%llu", static_cast<unsigned long long>(record.wait_steps()));
      ImGui::TableNextColumn();
      ImGui::Text("%llu", static_cast<unsigned long long>(record.static_pending_steps()));
      ImGui::TableNextColumn();
      ImGui::Text("%u", record.deferral_count);
      ImGui::TableNextColumn();
      if (record.deferral_count > 0) {
        ImGui::Text("%s limit %zu occupancy %zu demand %zu @step %llu",
                    deferral_category_name(record.last_deferral_category),
                    record.last_deferral_limit, record.last_deferral_occupancy,
                    record.last_deferral_demand,
                    static_cast<unsigned long long>(record.last_deferral_step));
      } else {
        ImGui::TextDisabled("-");
      }
    }
    ImGui::EndTable();
  }
  if (!snap.region_splits.empty()) {
    ImGui::Separator();
    ImGui::TextUnformatted("Region body splits (Full)");
    if (ImGui::BeginTable("region_splits", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
      ImGui::TableSetupColumn("Chunk");
      ImGui::TableSetupColumn("State");
      ImGui::TableSetupColumn("Homed");
      ImGui::TableSetupColumn("Awake");
      ImGui::TableSetupColumn("Sleeping");
      ImGui::TableHeadersRow();
      for (const RegionSplit& split : snap.region_splits) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::Text("%d,%d", split.coord.cx, split.coord.cz);
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(region_state_name(split.state));
        ImGui::TableNextColumn();
        ImGui::Text("%u", split.bodies_homed);
        ImGui::TableNextColumn();
        ImGui::Text("%u", split.bodies_awake);
        ImGui::TableNextColumn();
        ImGui::Text("%u", split.bodies_sleeping);
      }
      ImGui::EndTable();
    }
  }
}

void tab_persistence(const PhysicsSnapshot& snap) {
  const PersistenceSummary& p = snap.persistence;
  kv("Saves", "%llu (failures %llu), total %.2f ms",
     static_cast<unsigned long long>(p.saves),
     static_cast<unsigned long long>(p.save_failures), p.total_save_ms);
  kv("Loads", "%llu (failures %llu), total %.2f ms",
     static_cast<unsigned long long>(p.loads),
     static_cast<unsigned long long>(p.load_failures), p.total_load_ms);
  kv("Last save", "%.2f ms (capture %.2f, write %.2f)", p.last_save_ms, p.last_capture_ms,
     p.last_write_ms);
  kv("Bytes", "written %llu, read %llu, descriptors %llu",
     static_cast<unsigned long long>(p.total_bytes_written),
     static_cast<unsigned long long>(p.total_bytes_read),
     static_cast<unsigned long long>(p.total_descriptor_bytes));
  kv("Peak snapshot bytes", "%llu (S21 budget 451072 B)",
     static_cast<unsigned long long>(p.peak_snapshot_bytes));
  kv("Load recooks", "%llu shapes, %llu chunks dropped, %llu teleports discarded",
     static_cast<unsigned long long>(p.total_shapes_cooked_on_load),
     static_cast<unsigned long long>(p.total_chunks_dropped),
     static_cast<unsigned long long>(p.total_discarded_teleports));
  if (p.has_last) {
    ImGui::Separator();
    ImGui::TextUnformatted("Last operation");
    kv("Kind/result", "%s, %s", p.last.is_save ? "save" : "load", p.last.ok ? "ok" : "failed");
    kv("Chunks", "written %zu, kept %zu, loaded %zu, dropped %zu, retained %zu",
       p.last.chunks_written, p.last.chunks_kept, p.last.chunks_loaded, p.last.chunks_dropped,
       p.last.retained_chunks);
    kv("Bodies", "saved %zu, loaded %zu", p.last.bodies_saved, p.last.bodies_loaded);
  }
}

}  // namespace

void EditorApp::build_physics_panel() {
  probe_.physics_visible = true;
  ImGui::SetNextWindowSize(ImVec2(760.0f * last_dpi_, 640.0f * last_dpi_),
                           ImGuiCond_FirstUseEver);
  if (!ImGui::Begin("Physics Observatory", &physics_visible_)) {
    probe_.physics_canvas = UiRect{};
    probe_.physics_window = UiRect{};
    ImGui::End();
    return;
  }
  {
    const ImVec2 pos = ImGui::GetWindowPos();
    probe_.physics_window =
        UiRect{pos.x, pos.y, ImGui::GetWindowWidth(), ImGui::GetWindowHeight(), true};
  }
  if (!physics_panel_.attached()) {
    ImGui::TextDisabled("(no physics world attached)");
    ImGui::TextDisabled("Attach a live PhysicsWorld to inspect physics state.");
    probe_.physics_canvas = UiRect{};
    ImGui::End();
    return;
  }
  const PhysicsSnapshot* snap = physics_panel_.snapshot();
  if (snap == nullptr) {
    ImGui::TextDisabled("Waiting for first snapshot... %s", physics_panel_.last_error().c_str());
    if (ImGui::Button("Refresh now")) physics_panel_.refresh_now();
    probe_.physics_canvas = UiRect{};
    ImGui::End();
    return;
  }
  const auto frame = physics_panel_.debug_frame();
  ImGui::Text("Step %llu | refreshes %llu | frame builds %llu",
              static_cast<unsigned long long>(snap->step_index),
              static_cast<unsigned long long>(physics_panel_.refresh_count()),
              static_cast<unsigned long long>(physics_panel_.frame_build_count()));
  ImGui::SameLine();
  if (ImGui::Button("Refresh now")) physics_panel_.refresh_now();
  ImGui::SameLine();
  if (ImGui::Button("Publish debug frame")) physics_panel_.publish_debug_frame();

  if (ImGui::BeginTabBar("physics_tabs")) {
    struct TabDef {
      PhysicsPanelTab tab;
      const char* label;
    };
    const TabDef tabs[] = {
        {PhysicsPanelTab::Overview, "Overview"},
        {PhysicsPanelTab::Stages, "Stages"},
        {PhysicsPanelTab::ContactsIslands, "Contacts & Islands"},
        {PhysicsPanelTab::History, "History"},
        {PhysicsPanelTab::Memory, "Memory"},
        {PhysicsPanelTab::Cook, "Cook"},
        {PhysicsPanelTab::Regions, "Regions"},
        {PhysicsPanelTab::Persistence, "Persistence"},
        {PhysicsPanelTab::Anomalies, "Anomalies"},
        {PhysicsPanelTab::DebugView, "Debug View"},
    };
    const PhysicsPanelTab desired_tab = physics_panel_.tab();
    const bool force_tab = physics_panel_.tab_force_pending();
    for (const TabDef& def : tabs) {
      const bool force_this = force_tab && def.tab == desired_tab;
      if (ImGui::BeginTabItem(def.label, nullptr,
                              force_this ? ImGuiTabItemFlags_SetSelected : 0)) {
        if (force_tab && def.tab != desired_tab) {
          // Stale ImGui selection during a forced switch: the
          // desired tab is selected later in this same loop.
          ImGui::EndTabItem();
          continue;
        }
        physics_panel_.set_tab_rendered(def.tab);
        switch (def.tab) {
          case PhysicsPanelTab::Overview: tab_overview(*snap); break;
          case PhysicsPanelTab::Stages: tab_stages(*snap, physics_panel_); break;
          case PhysicsPanelTab::ContactsIslands:
            tab_contacts_islands(*snap, frame.get());
            break;
          case PhysicsPanelTab::History: tab_history(*snap, physics_panel_); break;
          case PhysicsPanelTab::Memory: tab_memory(*snap); break;
          case PhysicsPanelTab::Cook: tab_cook(*snap); break;
          case PhysicsPanelTab::Regions: tab_regions(*snap); break;
          case PhysicsPanelTab::Persistence: tab_persistence(*snap); break;
          case PhysicsPanelTab::Anomalies: {
            AnomalyFilter& filter = physics_panel_.anomaly_filter();
            const char* kind_names[kAnomalyKindCount + 1] = {"All kinds"};
            for (std::size_t i = 0; i < kAnomalyKindCount; ++i) {
              kind_names[i + 1] = to_string(static_cast<AnomalyKind>(i));
            }
            int kind_index = filter.kind.has_value()
                                 ? static_cast<int>(filter.kind.value()) + 1
                                 : 0;
            if (ImGui::Combo("Kind", &kind_index, kind_names,
                             static_cast<int>(kAnomalyKindCount) + 1)) {
              filter.kind = kind_index == 0
                                ? std::nullopt
                                : std::optional<AnomalyKind>(
                                      static_cast<AnomalyKind>(kind_index - 1));
            }
            long long step_min = static_cast<long long>(filter.step_min);
            long long step_max = filter.step_max == ~0ull
                                     ? -1
                                     : static_cast<long long>(filter.step_max);
            ImGui::InputScalar("Step min", ImGuiDataType_S64, &step_min);
            ImGui::InputScalar("Step max (-1 = none)", ImGuiDataType_S64, &step_max);
            filter.step_min = step_min < 0 ? 0 : static_cast<std::uint64_t>(step_min);
            filter.step_max =
                step_max < 0 ? ~0ull : static_cast<std::uint64_t>(step_max);
            const AnomalyQueryResult result = physics_panel_.query_anomalies(filter);
            ImGui::Text("Ring: %zu events (seq %llu..%llu), lost %llu (gap %llu), "
                        "matching %zu%s",
                        result.total_in_ring,
                        static_cast<unsigned long long>(result.first_sequence),
                        static_cast<unsigned long long>(result.last_sequence),
                        static_cast<unsigned long long>(result.lost_events),
                        static_cast<unsigned long long>(result.sequence_gap),
                        result.total_matching, result.truncated_by_cap ? " (capped)" : "");
            if (ImGui::BeginTable("anomalies", 6,
                                  ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                                      ImGuiTableFlags_ScrollY,
                                  ImVec2(0.0f, 260.0f))) {
              ImGui::TableSetupColumn("Seq");
              ImGui::TableSetupColumn("Step");
              ImGui::TableSetupColumn("Kind");
              ImGui::TableSetupColumn("Body");
              ImGui::TableSetupColumn("Region");
              ImGui::TableSetupColumn("Count");
              ImGui::TableHeadersRow();
              for (const AnomalyEvent& event : result.matches) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::Text("%llu", static_cast<unsigned long long>(event.sequence));
                ImGui::TableNextColumn();
                ImGui::Text("%llu", static_cast<unsigned long long>(event.step_index));
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(to_string(event.kind));
                ImGui::TableNextColumn();
                ImGui::Text("%s", event.body.valid() ? event.body.to_string().c_str() : "-");
                ImGui::TableNextColumn();
                ImGui::Text("%d,%d", event.region.cx, event.region.cz);
                ImGui::TableNextColumn();
                ImGui::Text("%llu", static_cast<unsigned long long>(event.count));
              }
              ImGui::EndTable();
            }
            ImGui::Separator();
            ImGui::TextUnformatted("Counters (exact, cumulative)");
            for (std::size_t i = 0; i < kAnomalyKindCount; ++i) {
              ImGui::Text("%s: %llu", to_string(static_cast<AnomalyKind>(i)),
                          static_cast<unsigned long long>(snap->anomalies.counts[i]));
            }
            break;
          }
          case PhysicsPanelTab::DebugView: {
            PhysicsVizToggles& viz = physics_panel_.viz();
            ImGui::Checkbox("Contacts", &viz.contacts);
            ImGui::SameLine();
            ImGui::Checkbox("Normals", &viz.normals);
            ImGui::SameLine();
            ImGui::Checkbox("Body AABBs", &viz.body_aabbs);
            ImGui::SameLine();
            ImGui::Checkbox("Islands", &viz.islands);
            ImGui::SameLine();
            ImGui::Checkbox("Sleep tint", &viz.sleep_tint);
            ImGui::SameLine();
            ImGui::Checkbox("Region bounds", &viz.region_bounds);
            ImGui::Checkbox("Viewport overlay (3D)", &viz.viewport_overlay);
            if (frame == nullptr) {
              ImGui::TextDisabled("(no debug frame published yet)");
              probe_.physics_canvas = UiRect{};
              break;
            }
            ImGui::Text("Frame step %llu: %zu/%zu contacts, %zu/%zu bodies, %zu/%zu islands, "
                        "%zu/%zu regions%s (build %.3f ms)",
                        static_cast<unsigned long long>(frame->step_index),
                        frame->contacts.size(), frame->total_contact_points,
                        frame->bodies.size(), frame->total_bodies, frame->islands.size(),
                        frame->total_islands, frame->regions.size(), frame->total_regions,
                        frame->any_truncated() ? " [TRUNCATED]" : "", frame->build_ms);
            // Top-down (X/Z) canvas over the frame's world bounds.
            double min_x = 0.0, min_z = 0.0, max_x = 500.0, max_z = 500.0;
            bool have_bounds = false;
            const auto extend = [&](double x, double z) {
              if (!have_bounds) {
                min_x = max_x = x;
                min_z = max_z = z;
                have_bounds = true;
                return;
              }
              min_x = std::min(min_x, x);
              max_x = std::max(max_x, x);
              min_z = std::min(min_z, z);
              max_z = std::max(max_z, z);
            };
            for (const DebugRegion& region : frame->regions) {
              extend(region.origin.x, region.origin.z);
              extend(region.origin.x + region.size_m, region.origin.z + region.size_m);
            }
            for (const DebugBody& body : frame->bodies) {
              extend(body.aabb_min.x, body.aabb_min.z);
              extend(body.aabb_max.x, body.aabb_max.z);
            }
            if (max_x - min_x < 1.0) max_x = min_x + 1.0;
            if (max_z - min_z < 1.0) max_z = min_z + 1.0;
            const ImVec2 avail = ImGui::GetContentRegionAvail();
            const ImVec2 canvas_size(std::max(avail.x, 64.0f), std::max(avail.y - 40.0f, 120.0f));
            const ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
            ImGui::InvisibleButton("##physics_canvas", canvas_size);
            probe_.physics_canvas =
                UiRect{canvas_pos.x, canvas_pos.y, canvas_size.x, canvas_size.y, true};
            const auto to_px = [&](double x, double z) {
              const float px = canvas_pos.x +
                               static_cast<float>((x - min_x) / (max_x - min_x)) * canvas_size.x;
              const float py = canvas_pos.y +
                               static_cast<float>((z - min_z) / (max_z - min_z)) * canvas_size.y;
              return ImVec2(px, py);
            };
            ImDrawList* draw = ImGui::GetWindowDrawList();
            draw->AddRectFilled(canvas_pos,
                                ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y),
                                IM_COL32(10, 12, 16, 255));
            draw->PushClipRect(canvas_pos,
                               ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y),
                               true);
            if (viz.region_bounds) {
              for (const DebugRegion& region : frame->regions) {
                const ImU32 color = region.state == 1   ? IM_COL32(70, 160, 90, 255)
                                    : region.state == 2 ? IM_COL32(90, 110, 160, 255)
                                                        : IM_COL32(200, 160, 60, 255);
                draw->AddRect(to_px(region.origin.x, region.origin.z),
                              to_px(region.origin.x + region.size_m,
                                    region.origin.z + region.size_m),
                              color, 0.0f, 0, 2.0f);
                const ImVec2 label = to_px(region.origin.x, region.origin.z);
                char text[64];
                std::snprintf(text, sizeof(text), "%d,%d %s", region.coord.cx, region.coord.cz,
                              region_state_name(region.state));
                draw->AddText(ImVec2(label.x + 3.0f, label.y + 3.0f), color, text);
              }
            }
            if (viz.islands) {
              for (const DebugIsland& island : frame->islands) {
                draw->AddRect(to_px(island.aabb_min.x, island.aabb_min.z),
                              to_px(island.aabb_max.x, island.aabb_max.z),
                              island_color(island.island_index, island.sleeping), 0.0f, 0, 2.5f);
              }
            }
            if (viz.body_aabbs) {
              for (const DebugBody& body : frame->bodies) {
                ImU32 color = IM_COL32(200, 200, 210, 200);
                if (viz.sleep_tint && body.sleeping) color = IM_COL32(90, 110, 160, 200);
                if (body.type == BodyType::Static) color = IM_COL32(120, 120, 130, 160);
                if (body.type == BodyType::Kinematic) color = IM_COL32(240, 200, 80, 220);
                draw->AddRect(to_px(body.aabb_min.x, body.aabb_min.z),
                              to_px(body.aabb_max.x, body.aabb_max.z), color);
              }
            }
            if (viz.contacts) {
              for (const DebugContactPoint& point : frame->contacts) {
                const ImVec2 center = to_px(point.position.x, point.position.z);
                draw->AddCircleFilled(center, 3.0f, IM_COL32(255, 80, 80, 255));
                if (viz.normals) {
                  const double scale = (max_x - min_x) * 0.02;
                  draw->AddLine(center,
                                to_px(point.position.x + point.normal.x * scale,
                                      point.position.z + point.normal.z * scale),
                                IM_COL32(255, 180, 80, 255), 1.5f);
                }
              }
            }
            draw->PopClipRect();
            ImGui::TextDisabled("Top-down X/Z. Red dots: contacts (orange: A->B normal). "
                                "Blue-grey: sleeping. Green/yellow/blue region borders: "
                                "Active/StaticPending/Quiescent.");
            {
              std::size_t by_type[3] = {};
              std::size_t sleeping = 0;
              for (const DebugBody& body : frame->bodies) {
                by_type[static_cast<std::size_t>(body.type)] += 1;
                if (body.sleeping) ++sleeping;
              }
              ImGui::Text("Bodies in frame: %s %zu, %s %zu, %s %zu (%zu sleeping)",
                          body_type_name(BodyType::Static), by_type[0],
                          body_type_name(BodyType::Dynamic), by_type[1],
                          body_type_name(BodyType::Kinematic), by_type[2], sleeping);
            }
            break;
          }
          case PhysicsPanelTab::Count: break;
        }
        ImGui::EndTabItem();
      }
    }
    ImGui::EndTabBar();
  }
  ImGui::End();
}

void EditorApp::draw_physics_overlay() {
  probe_.physics_overlay_lines = 0;
  if (!physics_panel_.attached() || !physics_panel_.viz().viewport_overlay) return;
  const auto frame = physics_panel_.debug_frame();
  if (frame == nullptr || !probe_.viewport.valid) return;
  const PhysicsVizToggles& viz = physics_panel_.viz();
  ImDrawList* draw = ImGui::GetWindowDrawList();
  const auto project = [&](const world::WorldPosition& pos, float& x, float& y) {
    // Overlay projection is float (editor camera space); debug
    // visualization only, never fed back into simulation.
    return project_to_viewport(
        Vec3{static_cast<float>(pos.x), static_cast<float>(pos.y), static_cast<float>(pos.z)},
        x, y);
  };
  const auto line = [&](const world::WorldPosition& a, const world::WorldPosition& b, ImU32 color,
                        float thickness) {
    float ax, ay, bx, by;
    if (!project(a, ax, ay) || !project(b, bx, by)) return;
    draw->AddLine(ImVec2(ax, ay), ImVec2(bx, by), color, thickness);
    ++probe_.physics_overlay_lines;
  };
  if (viz.body_aabbs) {
    for (const DebugBody& body : frame->bodies) {
      ImU32 color = IM_COL32(200, 200, 210, 180);
      if (viz.sleep_tint && body.sleeping) color = IM_COL32(90, 110, 160, 180);
      world::WorldPosition corners[8];
      for (int i = 0; i < 8; ++i) {
        corners[i] = world::WorldPosition{(i & 1) ? body.aabb_max.x : body.aabb_min.x,
                                          (i & 2) ? body.aabb_max.y : body.aabb_min.y,
                                          (i & 4) ? body.aabb_max.z : body.aabb_min.z};
      }
      static constexpr int kEdges[12][2] = {{0, 1}, {0, 2}, {0, 4}, {1, 3}, {1, 5}, {2, 3},
                                            {2, 6}, {3, 7}, {4, 5}, {4, 6}, {5, 7}, {6, 7}};
      for (const auto& edge : kEdges) line(corners[edge[0]], corners[edge[1]], color, 1.0f);
    }
  }
  if (viz.islands) {
    for (const DebugIsland& island : frame->islands) {
      const ImU32 color = island_color(island.island_index, island.sleeping);
      const world::WorldPosition a{island.aabb_min.x, island.aabb_min.y, island.aabb_min.z};
      const world::WorldPosition b{island.aabb_max.x, island.aabb_min.y, island.aabb_min.z};
      const world::WorldPosition c{island.aabb_max.x, island.aabb_min.y, island.aabb_max.z};
      const world::WorldPosition d{island.aabb_min.x, island.aabb_min.y, island.aabb_max.z};
      line(a, b, color, 2.0f);
      line(b, c, color, 2.0f);
      line(c, d, color, 2.0f);
      line(d, a, color, 2.0f);
    }
  }
  if (viz.contacts) {
    for (const DebugContactPoint& point : frame->contacts) {
      float x, y;
      if (!project(point.position, x, y)) continue;
      draw->AddCircleFilled(ImVec2(x, y), 3.0f, IM_COL32(255, 80, 80, 255));
      ++probe_.physics_overlay_lines;
      if (viz.normals) {
        const world::WorldPosition tip{point.position.x + point.normal.x * 0.5,
                                       point.position.y + point.normal.y * 0.5,
                                       point.position.z + point.normal.z * 0.5};
        line(point.position, tip, IM_COL32(255, 180, 80, 255), 1.5f);
      }
    }
  }
  if (viz.region_bounds) {
    for (const DebugRegion& region : frame->regions) {
      const ImU32 color = region.state == 1 ? IM_COL32(70, 160, 90, 160)
                                            : IM_COL32(200, 160, 60, 160);
      const world::WorldPosition a{region.origin.x, region.origin.y, region.origin.z};
      const world::WorldPosition b{region.origin.x + region.size_m, region.origin.y,
                                   region.origin.z};
      const world::WorldPosition c{region.origin.x + region.size_m, region.origin.y,
                                   region.origin.z + region.size_m};
      const world::WorldPosition d{region.origin.x, region.origin.y,
                                   region.origin.z + region.size_m};
      line(a, b, color, 1.5f);
      line(b, c, color, 1.5f);
      line(c, d, color, 1.5f);
      line(d, a, color, 1.5f);
    }
  }
}

}  // namespace wf::editor
