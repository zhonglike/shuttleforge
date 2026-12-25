// Shuttleforge software-layer integration slice
// (2026-12-25): proves the separately landed P1 (CSM/DRS),
// P2 (streaming/HLOD/vegetation), P3 (terrain/character)
// and M11 (saltflat scene data) CPU layers compose into
// one deterministic world simulation. This is a CPU
// software integration harness only: nothing here touches
// the RHI, a GPU, shaders, or the editor, and it proves
// nothing about real-GPU frame cost or image quality
// (real GPU NOT_VERIFIED). M7 delivery gate untouched.
//
// Data source: assets/scene_prep/saltflat_road.json, the
// same prep file the M11 loader (tools/m11_scene_loader.py)
// consumes; this harness reads it directly instead of
// invoking Python. Day-cycle keyframes mirror
// tools/m8_day_cycle.py environment_at (sun elevation /
// exposure / fog band only) so CSM light direction is
// driven by the same coupled environment state.
#include "catch_amalgamated.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <vector>

#include "third_party/nlohmann/json.hpp"
#include "weftforge/physics/terrain_collision.h"
#include "weftforge/render/csm_drs.h"
#include "weftforge/world/world_streaming.h"

using namespace wf;
using namespace wf::physics;
using namespace wf::render;
using namespace wf::world;

namespace {

// ---- M8 environment mirror (subset) -------------------------------
// Keyframes copied from tools/m8_day_cycle.py _KEYS:
// hour, sun_elev_deg, exposure_ev, fog_start_m, fog_end_m.
struct EnvKey {
  float hour, elev_deg, exposure_ev, fog_start, fog_end;
};
constexpr EnvKey kEnvKeys[] = {
    {0.0f, -18.0f, -2.0f, 60.0f, 300.0f},
    {5.0f, -6.0f, -1.0f, 80.0f, 380.0f},
    {6.5f, 2.0f, 0.2f, 120.0f, 460.0f},
    {8.0f, 18.0f, 1.0f, 220.0f, 700.0f},
    {12.0f, 55.0f, 1.3f, 300.0f, 900.0f},
    {17.0f, 16.0f, 1.0f, 220.0f, 700.0f},
    {18.7f, 4.5f, 0.4f, 180.0f, 520.0f},
    {19.6f, -1.0f, -0.2f, 120.0f, 440.0f},
    {21.0f, -10.0f, -1.4f, 80.0f, 340.0f},
    {24.0f, -18.0f, -2.0f, 60.0f, 300.0f},
};

struct EnvState {
  float elev_deg = 0.0f;
  float exposure_ev = 0.0f;
  float fog_start = 0.0f;
  float fog_end = 0.0f;
  Vec3 sun_direction{};  // toward the sun, unit length
  bool sun_above_horizon = false;
};

EnvState environment_at(float hour) {
  float h = std::fmod(hour, 24.0f);
  if (h < 0.0f) h += 24.0f;
  EnvState out;
  for (std::size_t i = 0; i + 1 < sizeof(kEnvKeys) / sizeof(kEnvKeys[0]);
       ++i) {
    const EnvKey& a = kEnvKeys[i];
    const EnvKey& b = kEnvKeys[i + 1];
    if (h < a.hour || h > b.hour) continue;
    float u = (h - a.hour) / (b.hour - a.hour);
    u = u * u * (3.0f - 2.0f * u);  // smoothstep, as Python
    auto lerp = [u](float x, float y) { return x + (y - x) * u; };
    out.elev_deg = lerp(a.elev_deg, b.elev_deg);
    out.exposure_ev = lerp(a.exposure_ev, b.exposure_ev);
    out.fog_start = lerp(a.fog_start, b.fog_start);
    out.fog_end = lerp(a.fog_end, b.fog_end);
    const float az = (h - 6.0f) * 15.0f * 3.14159265f / 180.0f;
    const float el = out.elev_deg * 3.14159265f / 180.0f;
    out.sun_direction = {std::cos(el) * std::cos(az), std::sin(el),
                         std::cos(el) * std::sin(az)};
    out.sun_above_horizon = out.elev_deg > 0.0f;
    return out;
  }
  return out;
}

// ---- deterministic procedural heightfield -------------------------
// Gentle saltflat undulation; slopes stay walkable so the
// character path tests grounding, not cliff blocking
// (that is covered by the P3 unit tests).
HeightfieldGrid make_terrain() {
  constexpr std::int32_t kN = 101;  // 500 m at 5 m cells
  std::vector<float> heights;
  heights.reserve(kN * kN);
  for (std::int32_t iz = 0; iz < kN; ++iz) {
    for (std::int32_t ix = 0; ix < kN; ++ix) {
      const float x = -250.0f + static_cast<float>(ix) * 5.0f;
      const float z = -250.0f + static_cast<float>(iz) * 5.0f;
      heights.push_back(0.6f * std::sin(x * 0.02f) *
                            std::cos(z * 0.017f) +
                        0.002f * (x + z));
    }
  }
  return HeightfieldGrid({-250.0f, 0.0f, -250.0f}, 5.0f, kN, kN,
                         std::move(heights));
}

// ---- saltflat entities (M11 prep data) ----------------------------
struct SceneData {
  std::vector<HlodObject> objects;
  std::size_t poles = 0;
  std::size_t grass = 0;
  std::size_t overshoot = 0;  // entities outside extent (M11 diag)
  float fog_start = 0.0f;
  float fog_end = 0.0f;
};

SceneData load_saltflat(const StreamingPlanner& planner) {
  SceneData data;
#ifdef WF_SOURCE_DIR
  const std::string path =
      std::string(WF_SOURCE_DIR) + "/assets/scene_prep/saltflat_road.json";
#else
  const std::string path = "assets/scene_prep/saltflat_road.json";
#endif
  std::ifstream in(path);
  REQUIRE(in.good());
  nlohmann::json scene;
  in >> scene;
  REQUIRE(scene["scene"] == "saltflat_road");
  data.fog_start = scene["fog"]["start_m"].get<float>();
  data.fog_end = scene["fog"]["end_m"].get<float>();

  std::uint64_t next_id = 1;
  auto add = [&](float x, float y, float z, float hx, float hy,
                 float hz, std::uint32_t tris, std::uint32_t material) {
    HlodObject obj;
    obj.id = next_id++;
    obj.bounds_min = {x - hx, y, z - hz};
    obj.bounds_max = {x + hx, y + hy, z + hz};
    obj.triangles_full = tris;
    obj.material_id = material;
    // Poles legitimately overshoot the diagonal extent
    // (M11 diagnostic); clamp into the streaming grid for
    // cell assignment, count the overshoot, never move
    // the entity itself.
    const float cx = std::clamp(x, -249.0f, 249.0f);
    const float cz = std::clamp(z, -249.0f, 249.0f);
    if (cx != x || cz != z) ++data.overshoot;
    const auto cell = planner.cell_at(cx, cz);
    REQUIRE(cell.has_value());
    obj.cell = *cell;
    data.objects.push_back(obj);
  };

  for (const auto& pole : scene["poles"]) {
    const auto& pos = pole["pos"];
    add(pos[0].get<float>(), 0.0f, pos[2].get<float>(), 0.3f,
        pole["height_m"].get<float>(), 0.3f, 800, 1);
    ++data.poles;
  }
  {
    const auto& pos = scene["bus_stop"]["pos"];
    const auto& size = scene["bus_stop"]["size_m"];
    add(pos[0].get<float>(), 0.0f, pos[2].get<float>(),
        size[0].get<float>() * 0.5f, size[1].get<float>(),
        size[2].get<float>() * 0.5f, 4000, 2);
    const auto& vpos = scene["vending_machine"]["pos"];
    const auto& vsize = scene["vending_machine"]["size_m"];
    add(vpos[0].get<float>(), 0.0f, vpos[2].get<float>(),
        vsize[0].get<float>() * 0.5f, vsize[1].get<float>(),
        vsize[2].get<float>() * 0.5f, 1200, 3);
  }
  for (const auto& tuft : scene["grass_tufts"]) {
    const auto& pos = tuft["pos"];
    add(pos[0].get<float>(), 0.0f, pos[2].get<float>(), 0.25f,
        tuft["height_m"].get<float>(), 0.25f, 60, 4);
    ++data.grass;
  }
  return data;
}

struct SliceStats {
  std::uint64_t hash = 0;
  std::size_t resident_final = 0;
  std::size_t desired_final = 0;
  std::size_t loads_total = 0;
  std::size_t unloads_total = 0;
  std::size_t tier_changes = 0;
  std::size_t veg_count = 0;
  std::size_t veg_stale_after_dig = 0;
  float char_min_y_in_pit = 0.0f;
  float pit_ground_before = 0.0f;
  float pit_ground_after = 0.0f;
  bool char_grounded_final = false;
  bool collision_resync_marked = false;
  float drs_min_scale = 1.0f;
  float drs_final_scale = 1.0f;
  std::size_t csm_fits_valid = 0;
  std::size_t frames_sun_up = 0;
};

std::uint64_t fnv_mix(std::uint64_t h, std::int64_t v) {
  for (int i = 0; i < 8; ++i) {
    h ^= static_cast<std::uint64_t>((v >> (i * 8)) & 0xff);
    h *= 1099511628211ull;
  }
  return h;
}
std::int64_t quantize(float v) {
  return static_cast<std::int64_t>(std::llround(v * 10000.0f));
}

SliceStats run_slice(std::uint64_t seed) {
  SliceStats stats;
  HeightfieldGrid terrain = make_terrain();
  REQUIRE(terrain.valid());

  StreamingConfig scfg;
  scfg.world_min_x = -250.0f;
  scfg.world_min_z = -250.0f;
  scfg.world_size_m = 500.0f;
  scfg.cell_size_m = 62.5f;  // 8x8 over the saltflat extent
  scfg.load_radius_m = 180.0f;
  scfg.hysteresis_m = 60.0f;
  scfg.core_radius_m = 90.0f;
  scfg.near_radius_m = 180.0f;
  scfg.load_budget_per_frame = 3;
  scfg.unload_budget_per_frame = 3;
  StreamingPlanner planner(scfg);
  REQUIRE(planner.valid());

  const SceneData scene = load_saltflat(planner);
  REQUIRE(scene.poles == 29);
  REQUIRE(scene.grass == 240);
  REQUIRE(scene.objects.size() == 271);
  // Scene fog band is the M8 sunset keyframe band.
  REQUIRE(scene.fog_start == 180.0f);
  REQUIRE(scene.fog_end == 520.0f);
  const EnvState sunset = environment_at(18.7f);
  REQUIRE(sunset.fog_start == scene.fog_start);
  REQUIRE(sunset.fog_end == scene.fog_end);
  REQUIRE(std::abs(sunset.elev_deg - 4.5f) < 1e-4f);

  // Vegetation: dry grass, masked off the diagonal road
  // (|x-z|/sqrt2 < 6 m is asphalt), grounded on terrain.
  VegetationSpecies grass;
  grass.id = 1;
  grass.max_slope = 0.35f;
  grass.min_height_m = -3.0f;
  grass.max_height_m = 3.0f;
  ScatterConfig scatter;
  scatter.seed = seed;
  scatter.area_min_x = -240.0f;
  scatter.area_min_z = -240.0f;
  scatter.area_size_m = 480.0f;
  scatter.spacing_m = 4.0f;
  scatter.density_mask = [](float x, float z) {
    const float road_dist = std::abs(x - z) * 0.70710678f;
    return road_dist < 6.0f ? 0.0f : 0.7f;
  };
  std::vector<VegetationInstance> veg =
      scatter_vegetation(scatter, {grass}, &terrain);
  REQUIRE(veg.size() > 500);
  {
    float max_ground_err = 0.0f;
    float min_road_dist = 1e9f;
    std::size_t off_terrain = 0;
    for (const auto& inst : veg) {
      const auto s = terrain.sample(inst.position.x, inst.position.z);
      if (!s.has_value()) { ++off_terrain; continue; }
      max_ground_err = std::max(
          max_ground_err, std::abs(inst.position.y - s->height));
      min_road_dist = std::min(
          min_road_dist,
          std::abs(inst.position.x - inst.position.z) * 0.70710678f);
    }
    REQUIRE(off_terrain == 0);
    REQUIRE(max_ground_err < 1e-4f);
    REQUIRE(min_road_dist >= 5.9f);
  }
  stats.veg_count = veg.size();
  VegetationIndex veg_index(veg, 16.0f);

  HlodConfig hcfg;
  hcfg.full_distance_m = 90.0f;
  hcfg.proxy_distance_m = 220.0f;
  hcfg.impostor_distance_m = 520.0f;
  hcfg.hysteresis_m = 15.0f;
  HlodSelector hlod(hcfg);
  REQUIRE(hlod.valid());
  std::vector<HlodTier> tiers(scene.objects.size(),
                              HlodTier::Culled);
  std::vector<char> tier_seen(scene.objects.size(), 0);

  // Character walks the road diagonal; camera flies the
  // same diagonal faster, streaming cells ahead/behind.
  const float diag = 0.70710678f;
  const auto start_ground = terrain.sample(-140.0f, -140.0f);
  REQUIRE(start_ground.has_value());
  CharacterController character(
      CharacterConfig{},
      {-140.0f, start_ground->height, -140.0f});

  DynamicResolutionController drs(DrsConfig{});
  const std::vector<float> splits =
      cascade_splits(0.5f, 400.0f, 4, 0.7f);
  REQUIRE(splits.size() == 5);
  for (std::size_t i = 1; i < splits.size(); ++i)
    REQUIRE(splits[i] > splits[i - 1]);
  REQUIRE(splits.back() == 400.0f);
  REQUIRE(cascade_for_distance(1.0f, splits, 0.1f).index == 0);
  REQUIRE(cascade_for_distance(399.0f, splits, 0.1f).index == 3);

  // Settle streaming at the camera start: resident must
  // converge to exactly the desired set.
  auto settle = [&](float x, float z) {
    FramePlan plan;
    for (int i = 0; i < 100; ++i) {
      plan = planner.update(x, z);
      stats.loads_total += plan.started_loads.size();
      stats.unloads_total += plan.started_unloads.size();
      planner.complete_all_in_flight();
      if (plan.pending_loads == 0 && plan.pending_unloads == 0 &&
          plan.started_loads.empty() &&
          plan.started_unloads.empty())
        break;
    }
    return plan;
  };
  const FramePlan initial = settle(-200.0f, -200.0f);
  REQUIRE(initial.pending_loads == 0);
  REQUIRE(planner.count_state(CellState::Loaded) ==
          initial.desired_cells);
  const std::vector<CellCoord> resident_initial =
      planner.cells_in_state(CellState::Loaded);
  REQUIRE(!resident_initial.empty());

  constexpr int kFrames = 900;
  constexpr float kDt = 1.0f / 60.0f;
  bool dug = false;
  float pit_x = 0.0f, pit_z = 0.0f;
  std::uint64_t terrain_version_before_dig = 0;
  stats.char_min_y_in_pit = 1e9f;

  for (int frame = 0; frame < kFrames; ++frame) {
    const float t = static_cast<float>(frame) /
                    static_cast<float>(kFrames - 1);
    const float cam_x = -200.0f + 400.0f * t;
    const float cam_z = -200.0f + 400.0f * t;
    const float hour = 16.0f + 3.8f * t;  // 16:00 -> 19:48
    const EnvState env = environment_at(hour);
    REQUIRE(env.fog_end > env.fog_start);
    REQUIRE(std::abs(env.sun_direction.length() - 1.0f) < 1e-4f);

    // Streaming follows the camera.
    const FramePlan plan = planner.update(cam_x, cam_z);
    stats.loads_total += plan.started_loads.size();
    stats.unloads_total += plan.started_unloads.size();
    planner.complete_all_in_flight();
    // Resident cells beyond the unload radius may only
    // exist as unload-budget backlog: exactly the plan's
    // pending_unloads, never an unexplained extra.
    std::size_t beyond_unload_radius = 0;
    for (const CellCoord c :
         planner.cells_in_state(CellState::Loaded)) {
      if (planner.rect_distance(c, cam_x, cam_z) >
          scfg.load_radius_m + scfg.hysteresis_m + 1e-3f)
        ++beyond_unload_radius;
    }
    REQUIRE(beyond_unload_radius == plan.pending_unloads);

    // HLOD tiers follow camera distance.
    for (std::size_t i = 0; i < scene.objects.size(); ++i) {
      const HlodObject& obj = scene.objects[i];
      const float cx = (obj.bounds_min.x + obj.bounds_max.x) * 0.5f;
      const float cz = (obj.bounds_min.z + obj.bounds_max.z) * 0.5f;
      const float dist =
          std::sqrt((cx - cam_x) * (cx - cam_x) +
                    (cz - cam_z) * (cz - cam_z));
      const HlodTier tier = hlod.update(obj.id, dist);
      if (tier_seen[i] && tier != tiers[i]) ++stats.tier_changes;
      tier_seen[i] = 1;
      tiers[i] = tier;
    }

    // Mid-run dig: pit centre offset 3 m perpendicular
    // from the character path so the character crosses
    // the pit wall and vegetation inside the dirty rect
    // goes stale.
    if (frame == 450 && !dug) {
      dug = true;
      const Vec3 p = character.state().position;
      pit_x = p.x + diag * 10.0f - diag * 3.0f;
      pit_z = p.z + diag * 10.0f + diag * 3.0f;
      const auto before = terrain.sample(pit_x, pit_z);
      REQUIRE(before.has_value());
      stats.pit_ground_before = before->height;
      terrain_version_before_dig = terrain.version();
      const DirtyRect dirty =
          terrain.apply_brush(pit_x, pit_z, 7.0f, -1.2f);
      REQUIRE(dirty.any);
      REQUIRE(terrain.version() == terrain_version_before_dig + 1);
      const auto after = terrain.sample(pit_x, pit_z);
      REQUIRE(after.has_value());
      stats.pit_ground_after = after->height;
      REQUIRE(stats.pit_ground_before - stats.pit_ground_after >
              0.9f);
      // Dirty rect -> sync marks: collision data changed
      // under the character's route, vegetation instances
      // inside the rect are stale until re-grounded.
      stats.collision_resync_marked = dirty.any;
      // Sync region = dirty rect expanded by one cell:
      // the brush edits samples, but bilinear sampling
      // means ground height also changes between the
      // outermost dirty sample and its untouched neighbour
      // (first run of this harness caught a 2.2 mm stale
      // instance just outside the unexpanded rect).
      const float pad = terrain.cell_size();
      const float rect_min_x =
          terrain.origin().x +
          static_cast<float>(dirty.min_ix) * terrain.cell_size() - pad;
      const float rect_max_x =
          terrain.origin().x +
          static_cast<float>(dirty.max_ix) * terrain.cell_size() + pad;
      const float rect_min_z =
          terrain.origin().z +
          static_cast<float>(dirty.min_iz) * terrain.cell_size() - pad;
      const float rect_max_z =
          terrain.origin().z +
          static_cast<float>(dirty.max_iz) * terrain.cell_size() + pad;
      for (auto& inst : veg) {
        if (inst.position.x < rect_min_x ||
            inst.position.x > rect_max_x ||
            inst.position.z < rect_min_z ||
            inst.position.z > rect_max_z)
          continue;
        const auto s =
            terrain.sample(inst.position.x, inst.position.z);
        REQUIRE(s.has_value());
        if (std::abs(inst.position.y - s->height) > 1e-4f) {
          ++stats.veg_stale_after_dig;
          inst.position.y = s->height;  // re-ground sync
        }
      }
      REQUIRE(stats.veg_stale_after_dig >= 1);
      float max_ground_err = 0.0f;
      std::size_t off_terrain = 0;
      for (const auto& inst : veg) {
        const auto s =
            terrain.sample(inst.position.x, inst.position.z);
        if (!s.has_value()) { ++off_terrain; continue; }
        max_ground_err = std::max(
            max_ground_err, std::abs(inst.position.y - s->height));
      }
      REQUIRE(off_terrain == 0);
      REQUIRE(max_ground_err < 1e-4f);
    }

    // Character walks; never penetrates the heightfield.
    CharacterInput input;
    input.move_dir = {diag, 0.0f, diag};
    input.speed = 4.0f;
    character.step(kDt, input, terrain);
    const Vec3 cp = character.state().position;
    const auto ground = terrain.sample(cp.x, cp.z);
    REQUIRE(ground.has_value());
    REQUIRE(cp.y >= ground->height - 1e-3f);
    if (dug) {
      const float pit_dist =
          std::sqrt((cp.x - pit_x) * (cp.x - pit_x) +
                    (cp.z - pit_z) * (cp.z - pit_z));
      if (pit_dist < 7.0f)
        stats.char_min_y_in_pit =
            std::min(stats.char_min_y_in_pit, cp.y);
    }

    // CSM follows the sun while it is up; cascade fits
    // must stay valid and cover their split range.
    if (env.sun_above_horizon) {
      ++stats.frames_sun_up;
      const Vec3 cam_pos{cam_x, 3.0f, cam_z};
      const Vec3 cam_fwd{diag, 0.0f, diag};
      const Vec3 cam_right{diag, 0.0f, -diag};
      const Vec3 cam_up{0.0f, 1.0f, 0.0f};
      const Vec3 light_dir = -env.sun_direction;
      for (std::size_t c = 0; c + 1 < splits.size(); ++c) {
        const CascadeFit fit = fit_cascade(
            cam_pos, cam_fwd, cam_right, cam_up, 0.96f, 1.78f,
            splits[c], splits[c + 1], light_dir, 2048, 60.0f);
        REQUIRE(fit.valid);
        REQUIRE(fit.split_near == splits[c]);
        REQUIRE(fit.split_far == splits[c + 1]);
        REQUIRE(fit.ortho_extent > 0.0f);
        REQUIRE(fit.texel_world_size > 0.0f);
        REQUIRE(fit.depth_far > fit.depth_near);
        // Snapped centre stays within one texel of the
        // sphere centre in light space (no swimming jump).
        REQUIRE((fit.snapped_center - fit.sphere_center).length() <=
                fit.texel_world_size * 1.5f);
        ++stats.csm_fits_valid;
      }
    }

    // DRS eats a deterministic simulated frame-time
    // sequence: calm, sustained overload, recovery.
    float frame_ms = frame < 300 ? 24.0f
                     : frame < 600 ? 58.0f
                                   : 15.0f;
    frame_ms += static_cast<float>(plan.started_loads.size()) * 1.5f;
    const float scale = drs.update(frame_ms);
    REQUIRE(scale >= 0.5f);
    REQUIRE(scale <= 1.0f);
    stats.drs_min_scale = std::min(stats.drs_min_scale, scale);
  }

  // End state: streaming settles exactly on desired set,
  // resident set moved with the camera.
  const FramePlan final_plan = settle(200.0f, 200.0f);
  REQUIRE(final_plan.pending_loads == 0);
  REQUIRE(final_plan.pending_unloads == 0);
  stats.resident_final = planner.count_state(CellState::Loaded);
  stats.desired_final = final_plan.desired_cells;
  // Hysteresis: resident is a superset of desired (band
  // cells inside load+hysteresis legitimately stay), and
  // nothing resident sits beyond the unload radius once
  // settled. Every desired cell must be Loaded.
  REQUIRE(stats.resident_final >= stats.desired_final);
  for (std::int32_t iz = 0; iz < planner.cells_per_side(); ++iz) {
    for (std::int32_t ix = 0; ix < planner.cells_per_side(); ++ix) {
      const CellCoord c{ix, iz};
      const float d = planner.rect_distance(c, 200.0f, 200.0f);
      if (d <= scfg.load_radius_m)
        REQUIRE(planner.state(c) == CellState::Loaded);
      if (planner.state(c) == CellState::Loaded)
        REQUIRE(d <= scfg.load_radius_m + scfg.hysteresis_m + 1e-3f);
    }
  }
  REQUIRE(stats.loads_total > resident_initial.size());
  REQUIRE(stats.unloads_total > 0);
  const std::vector<CellCoord> resident_final =
      planner.cells_in_state(CellState::Loaded);
  std::size_t overlap = 0;
  for (const CellCoord c : resident_final)
    if (std::find(resident_initial.begin(), resident_initial.end(),
                  c) != resident_initial.end())
      ++overlap;
  REQUIRE(overlap < resident_final.size());

  // HLOD: tiers actually changed with distance, batches
  // never exceed the full-detail triangle total.
  REQUIRE(stats.tier_changes > 0);
  const std::vector<HlodBatch> batches =
      build_hlod_batches(scene.objects, tiers, hlod);
  REQUIRE(!batches.empty());
  std::uint64_t batch_tris = 0;
  std::size_t batch_objects = 0;
  for (const auto& batch : batches) {
    batch_tris += batch.triangle_budget;
    batch_objects += batch.object_count;
  }
  std::uint64_t full_tris = 0;
  std::size_t culled = 0;
  for (std::size_t i = 0; i < scene.objects.size(); ++i) {
    full_tris += scene.objects[i].triangles_full;
    if (tiers[i] == HlodTier::Culled) ++culled;
  }
  REQUIRE(batch_objects + culled == scene.objects.size());
  REQUIRE(batch_tris <= full_tris);

  // Vegetation radius query near the final camera.
  const auto near_veg = veg_index.query_radius(200.0f, 200.0f, 60.0f);
  REQUIRE(!near_veg.empty());
  for (const std::uint32_t i : near_veg) {
    const Vec3& p = veg[i].position;
    REQUIRE(std::sqrt((p.x - 200.0f) * (p.x - 200.0f) +
                      (p.z - 200.0f) * (p.z - 200.0f)) <= 60.0f);
  }

  // Character fell into the pit and walked out grounded.
  REQUIRE(dug);
  REQUIRE(stats.collision_resync_marked);
  REQUIRE(stats.char_min_y_in_pit <
          stats.pit_ground_before - 0.4f);
  stats.char_grounded_final = character.state().grounded;
  REQUIRE(stats.char_grounded_final);
  const Vec3 cp = character.state().position;
  const auto ground = terrain.sample(cp.x, cp.z);
  REQUIRE(ground.has_value());
  REQUIRE(std::abs(cp.y - ground->height) < 1e-3f);

  // DRS reacted to overload and recovered, always in range.
  REQUIRE(stats.drs_min_scale <= 0.65f);
  stats.drs_final_scale = drs.scale();
  REQUIRE(stats.drs_final_scale >= 0.9f);
  REQUIRE(drs.samples() == static_cast<std::uint64_t>(kFrames));
  REQUIRE(stats.frames_sun_up > 0);
  REQUIRE(stats.frames_sun_up < static_cast<std::size_t>(kFrames));
  REQUIRE(stats.csm_fits_valid == stats.frames_sun_up * 4);

  // Whole-world state hash for the determinism check.
  std::uint64_t h = 1469598103934665603ull;
  for (const CellCoord c : resident_final) {
    h = fnv_mix(h, c.ix);
    h = fnv_mix(h, c.iz);
  }
  for (std::size_t i = 0; i < tiers.size(); ++i)
    h = fnv_mix(h, static_cast<std::int64_t>(tiers[i]));
  for (const auto& inst : veg) {
    h = fnv_mix(h, quantize(inst.position.x));
    h = fnv_mix(h, quantize(inst.position.y));
    h = fnv_mix(h, quantize(inst.position.z));
  }
  h = fnv_mix(h, static_cast<std::int64_t>(
                     character_state_hash(character.state())));
  h = fnv_mix(h, quantize(drs.scale()));
  h = fnv_mix(h, static_cast<std::int64_t>(terrain.version()));
  for (const float height : terrain.heights())
    h = fnv_mix(h, quantize(height));
  stats.hash = h;
  return stats;
}

}  // namespace

TEST_CASE("integration slice: saltflat world composes P1/P2/P3/M11",
          "[integration][p1][p2][p3][m11]") {
  const SliceStats a = run_slice(20261225ull);
  const SliceStats b = run_slice(20261225ull);
  // Deterministic: same seed, identical world state.
  REQUIRE(a.hash == b.hash);
  REQUIRE(a.resident_final == b.resident_final);
  REQUIRE(a.loads_total == b.loads_total);
  REQUIRE(a.unloads_total == b.unloads_total);
  REQUIRE(a.tier_changes == b.tier_changes);
  REQUIRE(a.veg_count == b.veg_count);
  REQUIRE(a.veg_stale_after_dig == b.veg_stale_after_dig);
  REQUIRE(a.drs_final_scale == b.drs_final_scale);
  // Different vegetation seed: different world.
  const SliceStats c = run_slice(42ull);
  REQUIRE(c.hash != a.hash);
  std::printf(
      "INTEGRATION_SLICE hash=%016llx resident=%zu desired=%zu "
      "loads=%zu unloads=%zu tier_changes=%zu veg=%zu "
      "veg_stale=%zu pit %.3f->%.3f char_min_y=%.3f "
      "drs_min=%.3f drs_final=%.3f csm_fits=%zu sun_frames=%zu\n",
      static_cast<unsigned long long>(a.hash), a.resident_final,
      a.desired_final, a.loads_total, a.unloads_total,
      a.tier_changes, a.veg_count, a.veg_stale_after_dig,
      a.pit_ground_before, a.pit_ground_after, a.char_min_y_in_pit,
      a.drs_min_scale, a.drs_final_scale, a.csm_fits_valid,
      a.frames_sun_up);
}
