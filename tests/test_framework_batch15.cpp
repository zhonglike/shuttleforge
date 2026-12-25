// WF-M7 batch15: B15-01..05 rts_td carrier five-loop
// (RTS + TD shared infrastructure), tiered scale
// records 10/100/500/1000 (+5000 exploratory),
// B15-06 skin class 3 skeletal model (CPU reference).
// Scale numbers are measurements on this VM, not
// performance promises. GPU / per-class shipping
// remain NOT VERIFIED.
#include "catch_amalgamated.hpp"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>

#include "weftforge/framework/rtstd.h"
#include "weftforge/framework/skin_render.h"
#include "weftforge/framework/template_infra.h"

using namespace wf::framework;
namespace {
RtsTdSession make_rts() {
  auto s = RtsTdSession::create(rtstd_default_rts_level());
  REQUIRE(s.ok());
  return s.value();
}
RtsTdSession make_td() {
  auto s = RtsTdSession::create(rtstd_default_td_level());
  REQUIRE(s.ok());
  return s.value();
}
void run_frames(RtsTdSession& s, int frames) {
  for (int i = 0; i < frames && s.phase() == RtsTdPhase::Playing;
       ++i)
    REQUIRE(s.frame().ok());
}
const char* kAnimeSkin =
    R"({"schema":"wf-skin v1","design_template":"anime","tokens":{)"
    R"("palette.background":"#1b1026","palette.surface":"#2c1b40",)"
    R"("palette.text":"#f6ecff","palette.accent":"#ff7ac8",)"
    R"("font.family":"MiSans","font.size_body":16,)"
    R"("layout.corner_radius":14,"layout.spacing":10}})";
}  // namespace

TEST_CASE("b15 rtstd rts playable loop", "[framework][b15]") {
  auto s = make_rts();
  REQUIRE(s.steps() == 0);
  REQUIRE(s.phase() == RtsTdPhase::Playing);
  REQUIRE(s.alive_count(true) == 6);
  REQUIRE(s.alive_count(false) == 4);

  // Pathfinding routes through the wall gap.
  auto path = s.find_path(4, 8, 29, 11);
  REQUIRE(path.size() > 25);
  bool through_gap = false;
  for (std::int64_t c : path)
    if (c % 32 == 16 && (c / 32 == 11 || c / 32 == 12))
      through_gap = true;
  REQUIRE(through_gap);
  REQUIRE(s.cell_blocked(16, 5));
  REQUIRE(!s.cell_blocked(16, 11));

  // Box selection picks exactly the player squad.
  auto picked = s.select_box(0.0, 0.0, 10.0, 24.0);
  REQUIRE(picked.ok());
  REQUIRE(picked.value() == 6);
  auto none = s.select_box(20.0, 0.0, 31.0, 24.0);
  REQUIRE(none.ok());
  REQUIRE(none.value() == 0);
  // Order with empty selection: named rejection.
  REQUIRE(!s.issue_order(RtsTdOrderKind::AttackMove, 29.5, 11.5)
               .ok());
  REQUIRE(s.select_box(0.0, 0.0, 10.0, 24.0).value() == 6);
  // Illegal target: rejection, queues untouched.
  REQUIRE(!s.issue_order(RtsTdOrderKind::Move, 99.0, 0.0).ok());
  REQUIRE(s.units()[0].queued_orders == 0);

  // Command queue: move, then shift-queued attack-move.
  REQUIRE(s.issue_order(RtsTdOrderKind::Move, 12.5, 11.5).ok());
  REQUIRE(s.issue_order(RtsTdOrderKind::AttackMove, 29.5, 11.5,
                        true)
              .ok());
  REQUIRE(s.units()[0].queued_orders == 2);

  // Pause contract: paused frames inert.
  REQUIRE(s.frame(true).ok());
  REQUIRE(s.paused());
  const std::uint64_t hash_paused = s.state_hash();
  const std::uint64_t steps_paused = s.steps();
  run_frames(s, 30);
  REQUIRE(s.steps() == steps_paused);
  REQUIRE(s.state_hash() == hash_paused);
  REQUIRE(s.frame(true).ok());
  REQUIRE(!s.paused());

  // Bot: queued orders execute, squad fights through
  // the gap and destroys the enemy base.
  for (int guard = 0; guard < 60 * 300 &&
                      s.phase() == RtsTdPhase::Playing;
       ++guard)
    REQUIRE(s.frame().ok());
  REQUIRE(s.phase() == RtsTdPhase::Won);
  REQUIRE(s.enemy_base_hp() <= 0.0);
  REQUIRE(s.kills() >= 1);
  // Terminal sticky.
  const std::uint64_t won_steps = s.steps();
  run_frames(s, 10);
  REQUIRE(s.steps() == won_steps);

  // Stop clears queues; restart restores.
  REQUIRE(s.restart().ok());
  REQUIRE(s.phase() == RtsTdPhase::Playing);
  REQUIRE(s.alive_count(true) == 6);
  REQUIRE(s.select_box(0.0, 0.0, 10.0, 24.0).value() == 6);
  REQUIRE(s.issue_order(RtsTdOrderKind::Move, 12.5, 11.5).ok());
  REQUIRE(s.issue_order(RtsTdOrderKind::Stop, 0.0, 0.0).ok());
  REQUIRE(s.units()[0].queued_orders == 0);
}

TEST_CASE("b15 rtstd dynamic obstacle repath", "[framework][b15]") {
  auto s = make_td();
  // One unit ordered east across open field.
  REQUIRE(s.select_box(20.0, 0.0, 31.0, 24.0).value() == 2);
  const std::uint64_t id = s.selection()[0];
  REQUIRE(s.select_ids({id}).ok());
  REQUIRE(!s.select_ids({99999}).ok());
  REQUIRE(s.issue_order(RtsTdOrderKind::Move, 10.5, 10.5).ok());
  run_frames(s, 30);
  const std::uint64_t repaths_before = s.repaths();
  // Block the direct row ahead: unit must repath and
  // still arrive (detour), never entering the cell.
  for (std::int64_t y = 8; y <= 13; ++y)
    REQUIRE(s.set_dynamic_obstacle(18, y, true).ok());
  REQUIRE(s.cell_blocked(18, 10));
  bool arrived = false;
  for (int guard = 0; guard < 60 * 60; ++guard) {
    REQUIRE(s.frame().ok());
    const auto& u = s.units()[0];
    REQUIRE(!(static_cast<std::int64_t>(u.x) == 18 &&
              u.y >= 8.0 && u.y < 14.0));
    if (std::abs(u.x - 10.5) < 0.4 && std::abs(u.y - 10.5) < 0.4) {
      arrived = true;
      break;
    }
  }
  REQUIRE(arrived);
  REQUIRE(s.repaths() > repaths_before);
  // Reserved / out-of-bounds obstacle rejections.
  REQUIRE(!s.set_dynamic_obstacle(30, 11, true).ok());
  REQUIRE(!s.set_dynamic_obstacle(-1, 0, true).ok());
  // Fully sealed gap: no path.
  auto rts = make_rts();
  REQUIRE(rts.set_dynamic_obstacle(16, 11, true).ok());
  REQUIRE(rts.set_dynamic_obstacle(16, 12, true).ok());
  REQUIRE(rts.find_path(4, 8, 29, 11).empty());
}

TEST_CASE("b15 rtstd td waves economy towers", "[framework][b15]") {
  auto s = make_td();
  REQUIRE(s.gold() == 150);
  REQUIRE(s.build_tower(20, 9).ok());
  REQUIRE(s.build_tower(20, 13).ok());
  REQUIRE(s.gold() == 50);
  REQUIRE(s.cell_blocked(20, 9));
  // Occupied / reserved rejections keep gold.
  REQUIRE(!s.build_tower(20, 9).ok());
  REQUIRE(!s.build_tower(30, 11).ok());
  REQUIRE(s.gold() == 50);
  // Production queue spends gold, unit arrives.
  REQUIRE(s.train_unit().ok());
  REQUIRE(s.gold() == 10);
  REQUIRE(s.production_queued() == 1);
  REQUIRE(!s.train_unit().ok());  // insufficient gold
  run_frames(s, 60 * 3);
  REQUIRE(s.production_queued() == 0);
  REQUIRE(s.alive_count(true) == 3);

  // Bot defense: build with bounty gold between
  // waves, start waves, clear all three.
  const std::int64_t spots[][2] = {{16, 9}, {16, 13}, {12, 9},
                                   {12, 13}, {24, 9}, {24, 13}};
  std::size_t spot = 0;
  for (int guard = 0; guard < 60 * 600 &&
                      s.phase() == RtsTdPhase::Playing;
       ++guard) {
    if (!s.wave_active() && s.wave_index() < s.wave_total()) {
      while (s.gold() >= 50 && spot < 6) {
        if (!s.build_tower(spots[spot][0], spots[spot][1]).ok())
          break;
        ++spot;
      }
      REQUIRE(s.start_next_wave().ok());
    }
    REQUIRE(s.frame().ok());
  }
  REQUIRE(s.phase() == RtsTdPhase::Won);
  REQUIRE(s.wave_index() == 3);
  REQUIRE(s.base_hp() > 0.0);
  REQUIRE(s.kills() >= 23);  // 5+8+10 wave units
  REQUIRE(s.towers().size() >= 3);

  // TD rule: tower sealing the only corridor rejected.
  RtsTdLevelDesc corridor;
  corridor.grid_w = 12;
  corridor.grid_h = 5;
  for (std::int64_t y = 0; y < 5; ++y)
    if (y != 2) corridor.blocked.push_back(y * 12 + 6);
  corridor.spawn_cell = 2 * 12 + 0;
  corridor.base_cell = 2 * 12 + 11;
  corridor.waves = {{3, 40.0, 6.0, 1.6, 1.0}};
  auto cs = RtsTdSession::create(corridor);
  REQUIRE(cs.ok());
  auto c = cs.value();
  auto blocked = c.build_tower(6, 2);
  REQUIRE(!blocked.ok());
  REQUIRE(blocked.error().message.find("block") !=
          std::string::npos);
  REQUIRE(c.gold() == 150);
  REQUIRE(c.build_tower(4, 1).ok());

  // Undefended base falls: Lost.
  RtsTdLevelDesc weak = rtstd_default_td_level();
  weak.units.clear();
  weak.base_hp = 60.0;
  weak.waves = {{6, 200.0, 20.0, 2.5, 0.5}};
  auto ws = RtsTdSession::create(weak);
  REQUIRE(ws.ok());
  auto w = ws.value();
  REQUIRE(w.start_next_wave().ok());
  for (int guard = 0; guard < 60 * 300 &&
                      w.phase() == RtsTdPhase::Playing;
       ++guard)
    REQUIRE(w.frame().ok());
  REQUIRE(w.phase() == RtsTdPhase::Lost);
  REQUIRE(w.base_hp() <= 0.0);
}

TEST_CASE("b15 rtstd edit save build evidence", "[framework][b15]") {
  // L2: tower damage edit changes kill speed.
  auto measure_kill_frames = [](double tower_damage) {
    auto s = make_td();
    RtsTdConfig cfg = s.config();
    cfg.tower_damage = tower_damage;
    REQUIRE(s.apply_config_edit(cfg).ok());
    REQUIRE(s.build_tower(20, 10).ok());
    REQUIRE(s.start_next_wave().ok());
    for (int f = 0; f < 60 * 120; ++f) {
      REQUIRE(s.frame().ok());
      if (s.kills() >= 1) return f;
    }
    return 60 * 120;
  };
  const int slow = measure_kill_frames(6.0);
  const int fast = measure_kill_frames(60.0);
  REQUIRE(fast < slow);
  // Illegal edit rejected, config retained.
  auto s = make_td();
  RtsTdConfig bad_cfg = s.config();
  bad_cfg.unit_damage = -1.0;
  REQUIRE(!s.apply_config_edit(bad_cfg).ok());
  REQUIRE(s.config().unit_damage == 10.0);

  // L3: mid-battle save restore hash + continuation.
  REQUIRE(s.build_tower(20, 9).ok());
  REQUIRE(s.start_next_wave().ok());
  run_frames(s, 60 * 8);
  const std::string save = s.serialize_save();
  const std::uint64_t hash_at_save = s.state_hash();
  run_frames(s, 60 * 5);
  const std::uint64_t hash_continued = s.state_hash();
  auto restored = make_td();
  REQUIRE(restored.load_save(save).ok());
  REQUIRE(restored.state_hash() == hash_at_save);
  run_frames(restored, 60 * 5);
  REQUIRE(restored.state_hash() == hash_continued);
  // Corrupt save: named rejection, live session intact.
  std::string corrupt = save;
  corrupt[corrupt.size() / 2] ^= 0x01;
  const std::uint64_t before = restored.state_hash();
  REQUIRE(!restored.load_save(corrupt).ok());
  REQUIRE(restored.state_hash() == before);

  // L5 evidence + L4 registry delivery gate.
  const std::string evidence = s.evidence_summary();
  REQUIRE(evidence.find("rtstd carrier") != std::string::npos);
  REQUIRE(evidence.find("wave=") != std::string::npos);
  REQUIRE(evidence.find("state_hash=") != std::string::npos);
  TemplateRegistry registry;
  std::string dup;
  RegisteredTemplate entry;
  entry.manifest.name = "rtstd_carrier";
  entry.manifest.template_class = TemplateClass::RtsTd;
  entry.manifest.depth_tier =
      adjudicated_depth_tier(TemplateClass::RtsTd);
  entry.manifest.entry_scene = "scenes/main.wfscene";
  entry.manifest.save_schema_version = 1;
  entry.manifest.requirements = {{SharedInterface::Assets, {1, 0}},
                                 {SharedInterface::TemplateMetadata,
                                  {1, 0}}};
  entry.design = DesignTemplate::SciFi;
  entry.copy.content_hash = content_hash_hex("rtstd content v1");
  entry.copy.migration_id =
      make_migration_id("", entry.copy.content_hash);
  entry.loops = {true, true, true, true, true};
  REQUIRE(registry.register_template(entry, &dup).ok());
  REQUIRE(registry.check_deliverable("rtstd_carrier").ok());
  TemplateRegistry incomplete;
  entry.manifest.name = "rtstd_partial";
  entry.loops = {true, true, false, true, true};
  REQUIRE(incomplete.register_template(entry, &dup).ok());
  auto gate = incomplete.check_deliverable("rtstd_partial");
  REQUIRE(!gate.ok());
  REQUIRE(gate.error().message.find("save") != std::string::npos);
}

TEST_CASE("b15 rtstd tiered scale records", "[framework][b15]") {
  // Measurements only: no frame-rate promise is
  // asserted. Tiers 10/100/500/1000, 5000 exploratory.
  const std::int64_t tiers[] = {10, 100, 500, 1000, 5000};
  for (std::int64_t total : tiers) {
    RtsTdLevelDesc d;
    d.grid_w = 96;
    d.grid_h = 96;
    d.base_cell = 48 * 96 + 2;
    d.enemy_base_cell = 48 * 96 + 93;
    d.enemy_base_hp = 1e9;
    d.base_hp = 1e9;
    d.config.time_limit_s = 3600.0;
    const std::int64_t half = total / 2;
    for (std::int64_t i = 0; i < half; ++i) {
      const double x = 6.0 + (i % 20) * 0.9;
      const double y = 8.0 + (i / 20) * 0.9;
      d.units.push_back({true, x, std::min(y, 90.0), 0.0});
    }
    for (std::int64_t i = 0; i < total - half; ++i) {
      const double x = 72.0 + (i % 20) * 0.9;
      const double y = 8.0 + (i / 20) * 0.9;
      d.units.push_back({false, x, std::min(y, 90.0), 0.0});
    }
    auto created = RtsTdSession::create(d);
    REQUIRE(created.ok());
    auto s = created.value();
    REQUIRE(s.select_box(0.0, 0.0, 48.0, 96.0).value() == half);
    const auto t0 = std::chrono::steady_clock::now();
    REQUIRE(s.issue_order(RtsTdOrderKind::AttackMove, 88.5, 48.5)
                .ok());
    const auto t1 = std::chrono::steady_clock::now();
    const int frames = total >= 5000 ? 30 : 60;
    // First frame carries per-unit A* repath cost.
    REQUIRE(s.frame().ok());
    const auto t15 = std::chrono::steady_clock::now();
    for (int f = 1; f < frames; ++f) REQUIRE(s.frame().ok());
    const auto t2 = std::chrono::steady_clock::now();
    const double path_first_frame_ms =
        std::chrono::duration<double, std::milli>(t15 - t1).count();
    const double order_ms =
        std::chrono::duration<double, std::milli>(t1 - t0).count();
    const double frame_ms =
        std::chrono::duration<double, std::milli>(t2 - t1).count() /
        frames;
    std::printf(
        "SCALE n=%lld order_ms=%.3f path_first_frame_ms=%.3f frame_ms=%.3f bytes=%llu "
        "alive=%lld repaths=%llu\n",
        static_cast<long long>(total), order_ms,
        path_first_frame_ms, frame_ms,
        static_cast<unsigned long long>(s.state_bytes_estimate()),
        static_cast<long long>(s.alive_count(true) +
                               s.alive_count(false)),
        static_cast<unsigned long long>(s.repaths()));
    REQUIRE(s.alive_count(true) > 0);
    REQUIRE(frame_ms < 1000.0);  // sanity bound, not a promise
    REQUIRE(s.state_bytes_estimate() > 0);
  }
}

TEST_CASE("b15 skin class 3 skeletal model", "[framework][b15]") {
  SkinRenderSession skin;
  const auto builtin = skin.binding();
  auto model = render_skin_skeletal_preview(builtin, 160, 160, 0.0);
  REQUIRE(model.ok());
  REQUIRE(model.value().joints == 15);
  REQUIRE(model.value().bones_drawn == 14);
  REQUIRE(model.value().pixels_covered > 500);
  REQUIRE(model.value().grade == SkinEvidenceGrade::CpuSoftware);
  REQUIRE(!model.value().gpu_verified);
  // Deterministic; walk phase changes pose frame.
  auto again = render_skin_skeletal_preview(builtin, 160, 160, 0.0);
  REQUIRE(again.value().hash == model.value().hash);
  auto stepped =
      render_skin_skeletal_preview(builtin, 160, 160, 1.2);
  REQUIRE(stepped.value().hash != model.value().hash);
  auto half_cycle =
      render_skin_skeletal_preview(builtin, 160, 160, 2.2);
  REQUIRE(half_cycle.value().hash != model.value().hash);
  // Skin switch changes frame; fallback restores exactly.
  REQUIRE(skin.apply_manifest(kAnimeSkin, "test").ok());
  auto anime =
      render_skin_skeletal_preview(skin.binding(), 160, 160, 0.0);
  REQUIRE(anime.value().hash != model.value().hash);
  REQUIRE(skin.fallback_default_skin("b15 test").ok());
  auto restored =
      render_skin_skeletal_preview(skin.binding(), 160, 160, 0.0);
  REQUIRE(restored.value().hash == model.value().hash);
  REQUIRE(!render_skin_skeletal_preview(builtin, 8, 160, 0.0).ok());
}
