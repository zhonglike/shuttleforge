// Building / construction data-layer tests (2026-12-25).
// CPU data layer only: no ghost rendering, no editor UI,
// no scene wiring. Real GPU NOT_VERIFIED (unchanged).
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "weftforge/framework/building.h"

using namespace wf::build;
namespace gp = wf::gameplay;
namespace ph = wf::physics;

namespace {

struct Fixture {
  PieceRegistry reg;
  gp::ItemRegistry items;
  Fixture() {
    REQUIRE(define_default_catalog(reg) == BuildError::None);
    for (const char* id : {"wood_plank", "nail", "stone"}) {
      gp::ItemDef d;
      d.id = id;
      d.name_key = std::string("item.") + id;
      d.max_stack = 999;
      REQUIRE(items.define(d) == gp::GameplayError::None);
    }
  }
  gp::Inventory stocked(std::int64_t plank, std::int64_t nail,
                        std::int64_t stone) {
    gp::Inventory inv(items, gp::InventoryConfig{});
    if (plank > 0)
      REQUIRE(inv.add("wood_plank", plank) ==
              gp::GameplayError::None);
    if (nail > 0)
      REQUIRE(inv.add("nail", nail) == gp::GameplayError::None);
    if (stone > 0)
      REQUIRE(inv.add("stone", stone) ==
              gp::GameplayError::None);
    return inv;
  }
};

ph::HeightfieldGrid flat_terrain(float extent = 16.0f) {
  const std::int32_t n =
      static_cast<std::int32_t>(extent * 2.0f) + 1;
  return ph::HeightfieldGrid(
      wf::Vec3{-extent, 0.0f, -extent}, 1.0f, n, n,
      std::vector<float>(static_cast<std::size_t>(n * n), 0.0f));
}

PlacementRequest req(const char* def, float x, float y, float z,
                     float yaw = 0.0f,
                     PlacementMode mode = PlacementMode::Free) {
  PlacementRequest r;
  r.def_id = def;
  r.position = {x, y, z};
  r.yaw_deg = yaw;
  r.mode = mode;
  return r;
}

struct CabinIds {
  std::vector<std::uint32_t> foundations;
  std::uint32_t door = 0;
  std::uint32_t window = 0;
  std::vector<std::uint32_t> east_wall;
  std::uint32_t roof_left = 0;
  std::uint32_t roof_right = 0;
  std::uint32_t stairs = 0;
};

// 4 foundations, 8 wall-like pieces (door south, window
// east), 2 roof panels, 1 stairs. Footprint x/z in [-2,2],
// foundation top y=0.5, wall top y=3.0, roof bottom y=3.0.
CabinIds build_cabin(Building& b, gp::Inventory& inv,
                     const ph::HeightfieldGrid& terrain) {
  CabinIds ids;
  auto place = [&](const char* def, float x, float y, float z,
                   float yaw = 0.0f) {
    PlaceResult r = b.place(req(def, x, y, z, yaw), &inv,
                            &terrain);
    REQUIRE(r.error == BuildError::None);
    REQUIRE(r.piece_id != 0);
    return r.piece_id;
  };
  for (float sx : {-1.0f, 1.0f})
    for (float sz : {-1.0f, 1.0f})
      ids.foundations.push_back(
          place("foundation_wood", sx, 0.25f, sz));
  ids.door = place("door_frame_wood", -1.0f, 1.75f, -1.9f);
  place("wall_wood", 1.0f, 1.75f, -1.9f);          // south
  place("wall_wood", -1.0f, 1.75f, 1.9f);          // north
  place("wall_wood", 1.0f, 1.75f, 1.9f);           // north
  place("wall_wood", -1.9f, 1.75f, -1.0f, 90.0f);  // west
  place("wall_wood", -1.9f, 1.75f, 1.0f, 90.0f);   // west
  ids.window =
      place("window_frame_wood", 1.9f, 1.75f, -1.0f, 90.0f);
  const std::uint32_t east_wall =
      place("wall_wood", 1.9f, 1.75f, 1.0f, 90.0f);
  ids.east_wall = {ids.window, east_wall};
  ids.roof_left = place("roof_wood", -1.0f, 3.075f, 0.0f);
  ids.roof_right = place("roof_wood", 1.0f, 3.075f, 0.0f);
  ids.stairs = place("stairs_wood", -1.0f, 0.25f, -3.0f);
  return ids;
}

}  // namespace

TEST_CASE("catalog registry and snap compatibility",
          "[building]") {
  Fixture f;
  REQUIRE(f.reg.size() == 9);
  for (const char* id :
       {"foundation_wood", "wall_wood", "floor_wood",
        "roof_wood", "door_frame_wood", "window_frame_wood",
        "stairs_wood", "pillar_wood", "beam_wood"}) {
    if (std::string(id) == "beam_wood") continue;  // 9th below
    REQUIRE(f.reg.find(id) != nullptr);
  }
  REQUIRE(f.reg.find("beam_wood") != nullptr);
  REQUIRE(f.reg.find("nope") == nullptr);
  PieceDef dup;
  dup.id = "wall_wood";
  REQUIRE(f.reg.define(dup) == BuildError::DuplicateDef);
  PieceDef bad;
  bad.id = "bad";
  bad.size = {0.0f, 1.0f, 1.0f};
  REQUIRE(f.reg.define(bad) == BuildError::InvalidDef);
  PieceDef bad_cost;
  bad_cost.id = "bad_cost";
  bad_cost.cost = {{"wood_plank", 0}};
  REQUIRE(f.reg.define(bad_cost) == BuildError::InvalidDef);

  REQUIRE(snap_compatible(SnapTag::FoundationTop,
                          SnapTag::WallBottom));
  REQUIRE(snap_compatible(SnapTag::WallBottom,
                          SnapTag::FoundationTop));
  REQUIRE(snap_compatible(SnapTag::WallTop,
                          SnapTag::RoofUnderside));
  REQUIRE(snap_compatible(SnapTag::PillarTop,
                          SnapTag::BeamEnd));
  REQUIRE(snap_compatible(SnapTag::WallSide,
                          SnapTag::WallSide));
  REQUIRE_FALSE(snap_compatible(SnapTag::WallTop,
                                SnapTag::WallTop));
  REQUIRE_FALSE(snap_compatible(SnapTag::FoundationTop,
                                SnapTag::RoofUnderside));
}

TEST_CASE("preview support overlap rotation snap",
          "[building]") {
  Fixture f;
  Building b(f.reg, BuildingConfig{});
  auto terrain = flat_terrain();

  // Floating wall: red, named Unsupported.
  PreviewResult floating =
      b.preview(req("wall_wood", 0.0f, 5.0f, 0.0f), &terrain);
  REQUIRE_FALSE(floating.valid);
  REQUIRE(floating.error == BuildError::Unsupported);
  REQUIRE(floating.reason == "Unsupported");

  // Unknown def / NaN named.
  REQUIRE(b.preview(req("nope", 0, 0, 0)).error ==
          BuildError::UnknownDef);
  REQUIRE(b.preview(req("wall_wood", NAN, 0, 0)).error ==
          BuildError::InvalidPlacement);

  REQUIRE(b.place(req("foundation_wood", 0.0f, 0.25f, 0.0f),
                  nullptr, &terrain)
              .error == BuildError::None);
  // Exact overlap with the foundation is rejected.
  PreviewResult overlap = b.preview(
      req("foundation_wood", 0.0f, 0.25f, 0.0f), &terrain);
  REQUIRE_FALSE(overlap.valid);
  REQUIRE(overlap.error == BuildError::Overlap);

  // Rotation step: snap mode rounds 50 -> 45 (default step),
  // free mode keeps 50. Both on the foundation (supported).
  PreviewResult snapped_yaw = b.preview(
      req("pillar_wood", 0.0f, 1.75f, 0.0f, 50.0f,
          PlacementMode::Snap),
      &terrain);
  REQUIRE(snapped_yaw.valid);
  REQUIRE(snapped_yaw.resolved_yaw_deg == 45.0f);
  PreviewResult free_yaw = b.preview(
      req("pillar_wood", 0.0f, 1.75f, 0.0f, 50.0f,
          PlacementMode::Free),
      &terrain);
  REQUIRE(free_yaw.valid);
  REQUIRE(free_yaw.resolved_yaw_deg == 50.0f);
  // 15-degree step configuration.
  BuildingConfig cfg15;
  cfg15.rotation_step_deg = 15.0f;
  Building b15(f.reg, cfg15);
  REQUIRE(b15.place(req("foundation_wood", 0.0f, 0.25f, 0.0f),
                    nullptr, &terrain)
              .error == BuildError::None);
  REQUIRE(b15.preview(req("pillar_wood", 0.0f, 1.75f, 0.0f,
                          50.0f, PlacementMode::Snap),
                      &terrain)
              .resolved_yaw_deg == 45.0f);
  REQUIRE(b15.preview(req("pillar_wood", 0.0f, 1.75f, 0.0f,
                          53.0f, PlacementMode::Snap),
                      &terrain)
              .resolved_yaw_deg == 60.0f);

  // Snap pull: wall requested 0.3m off a foundation snap
  // point is pulled exactly onto it.
  PreviewResult pulled = b.preview(
      req("wall_wood", 0.3f, 1.75f, 0.9f, 0.0f,
          PlacementMode::Snap),
      &terrain);
  REQUIRE(pulled.valid);
  REQUIRE(pulled.snapped);
  REQUIRE(pulled.snap_target != 0);
  REQUIRE(std::fabs(pulled.resolved_position.x) < 1e-4f);
  REQUIRE(pulled.supporter_ids.size() == 1);

  // Side adjacency is not support: a wall beside a standing
  // wall at the same height, bottom over air, stays red.
  Building b2(f.reg, BuildingConfig{});
  REQUIRE(b2.place(req("foundation_wood", -1.0f, 0.25f, 0.0f),
                   nullptr, &terrain)
              .error == BuildError::None);
  REQUIRE(b2.place(req("wall_wood", -1.0f, 1.75f, 0.0f),
                   nullptr, &terrain)
              .error == BuildError::None);
  PreviewResult beside = b2.preview(
      req("wall_wood", 1.0f, 1.75f, 0.0f, 0.0f,
          PlacementMode::Snap),
      &terrain);
  REQUIRE_FALSE(beside.valid);
  REQUIRE(beside.error == BuildError::Unsupported);
}

TEST_CASE("terrain fit named rejections", "[building]") {
  Fixture f;
  Building b(f.reg, BuildingConfig{});
  auto flat = flat_terrain();
  REQUIRE(b.preview(req("foundation_wood", 0.0f, 0.25f, 0.0f),
                    &flat)
              .valid);
  // Floating foundation.
  REQUIRE(b.preview(req("foundation_wood", 0.0f, 2.0f, 0.0f),
                    &flat)
              .error == BuildError::TerrainGap);
  // Buried foundation.
  REQUIRE(b.preview(req("foundation_wood", 0.0f, -2.0f, 0.0f),
                    &flat)
              .error == BuildError::TerrainGap);
  // Outside the heightfield.
  REQUIRE(b.preview(req("foundation_wood", 40.0f, 0.25f, 0.0f),
                    &flat)
              .error == BuildError::TerrainOutside);
  // Wall sunk into the ground.
  REQUIRE(b.preview(req("wall_wood", 0.0f, 0.75f, 0.0f), &flat)
              .error == BuildError::BuriedInTerrain);

  auto slope_terrain = [](float slope) {
    const std::int32_t n = 9;
    std::vector<float> h(static_cast<std::size_t>(n * n));
    for (std::int32_t iz = 0; iz < n; ++iz)
      for (std::int32_t ix = 0; ix < n; ++ix)
        h[static_cast<std::size_t>(iz * n + ix)] =
            (static_cast<float>(ix) - 4.0f) * slope;
    return ph::HeightfieldGrid(wf::Vec3{-4.0f, 0.0f, -4.0f},
                               1.0f, n, n, h);
  };
  auto steep = slope_terrain(0.5f);
  REQUIRE(b.preview(req("foundation_wood", 0.0f, 0.25f, 0.0f),
                    &steep)
              .error == BuildError::TerrainTooSteep);
  auto tilted = slope_terrain(0.34f);  // delta 0.68 > 0.6
  REQUIRE(b.preview(req("foundation_wood", 0.0f, 0.25f, 0.0f),
                    &tilted)
              .error == BuildError::TerrainHeightDelta);
  // Gentle slope within both limits is accepted when the
  // foundation bottom sits in the ground band.
  auto gentle = slope_terrain(0.2f);  // heights -0.2..0.2
  REQUIRE(b.preview(req("foundation_wood", 0.0f, 0.05f, 0.0f),
                    &gentle)
              .valid);
}

TEST_CASE("materials spend shortfall refund", "[building]") {
  Fixture f;
  Building b(f.reg, BuildingConfig{});
  auto terrain = flat_terrain();

  gp::Inventory poor = f.stocked(3, 0, 0);
  PlaceResult short_place = b.place(
      req("foundation_wood", 0.0f, 0.25f, 0.0f), &poor,
      &terrain);
  REQUIRE(short_place.error ==
          BuildError::InsufficientMaterials);
  REQUIRE(short_place.shortfall.size() == 2);
  REQUIRE(short_place.shortfall[0].item_id == "wood_plank");
  REQUIRE(short_place.shortfall[0].count == 3);  // 6-3
  REQUIRE(short_place.shortfall[1].item_id == "stone");
  REQUIRE(short_place.shortfall[1].count == 2);
  REQUIRE(poor.count_of("wood_plank") == 3);  // unchanged
  REQUIRE(b.standing_count() == 0);

  gp::Inventory inv = f.stocked(100, 100, 100);
  PlaceResult placed = b.place(
      req("foundation_wood", 0.0f, 0.25f, 0.0f), &inv,
      &terrain);
  REQUIRE(placed.error == BuildError::None);
  REQUIRE(inv.count_of("wood_plank") == 94);
  REQUIRE(inv.count_of("stone") == 98);
  PlaceResult wall = b.place(req("wall_wood", 0.0f, 1.75f, 0.9f),
                             &inv, &terrain);
  REQUIRE(wall.error == BuildError::None);
  REQUIRE(inv.count_of("wood_plank") == 89);
  REQUIRE(inv.count_of("nail") == 96);

  // Demolish wall: refund floor(5*0.5)=2 plank, floor(4*0.5)
  // =2 nail.
  DemolishResult dem = b.demolish(wall.piece_id, &inv);
  REQUIRE(dem.error == BuildError::None);
  REQUIRE(inv.count_of("wood_plank") == 91);
  REQUIRE(inv.count_of("nail") == 98);
  REQUIRE(b.find_piece(wall.piece_id)->standing == false);
  REQUIRE(b.demolish(wall.piece_id, &inv).error ==
          BuildError::PieceNotStanding);
  REQUIRE(b.demolish(9999, &inv).error ==
          BuildError::UnknownPiece);

  // Refund that cannot fit blocks the demolish entirely.
  gp::InventoryConfig tiny_cfg;
  tiny_cfg.slot_count = 1;
  tiny_cfg.hotbar_count = 1;
  gp::Inventory tiny(f.items, tiny_cfg);
  REQUIRE(tiny.add("stone", 999) == gp::GameplayError::None);
  DemolishResult blocked =
      b.demolish(placed.piece_id, &tiny);
  REQUIRE(blocked.error == BuildError::RefundNoSpace);
  REQUIRE(b.find_piece(placed.piece_id)->standing);
}

TEST_CASE("overload placement rolls back", "[building]") {
  Fixture f;
  PieceDef slab;
  slab.id = "heavy_slab";
  slab.kind = PieceKind::Roof;
  slab.size = {2.0f, 0.2f, 2.0f};
  slab.mass_kg = 500.0f;              // 4905 N
  slab.support_capacity_n = 1000.0f;  // link too weak
  slab.cost = {{"wood_plank", 1}};
  REQUIRE(f.reg.define(slab) == BuildError::None);

  Building b(f.reg, BuildingConfig{});
  auto terrain = flat_terrain();
  gp::Inventory inv = f.stocked(100, 100, 100);
  REQUIRE(b.place(req("foundation_wood", 0.0f, 0.25f, 0.0f),
                  &inv, &terrain)
              .error == BuildError::None);
  const std::int64_t plank_before = inv.count_of("wood_plank");
  PlaceResult r = b.place(req("heavy_slab", 0.0f, 0.6f, 0.0f),
                          &inv, &terrain);
  REQUIRE(r.error == BuildError::Overloaded);
  REQUIRE_FALSE(r.preview.valid);
  REQUIRE(b.standing_count() == 1);  // slab rolled back
  REQUIRE(inv.count_of("wood_plank") == plank_before);
}

TEST_CASE("damage repair and cascade", "[building]") {
  Fixture f;
  Building b(f.reg, BuildingConfig{});
  auto terrain = flat_terrain();
  gp::Inventory inv = f.stocked(100, 100, 100);
  REQUIRE(b.place(req("foundation_wood", 0.0f, 0.25f, 0.0f),
                  &inv, &terrain)
              .error == BuildError::None);
  PlaceResult pillar = b.place(
      req("pillar_wood", 0.0f, 1.75f, 0.0f), &inv, &terrain);
  REQUIRE(pillar.error == BuildError::None);
  PlaceResult beam = b.place(req("beam_wood", 0.9f, 3.1f, 0.0f),
                             &inv, &terrain);
  REQUIRE(beam.error == BuildError::None);
  REQUIRE(b.find_piece(beam.piece_id)->supporters.size() == 1);
  REQUIRE(b.find_piece(beam.piece_id)->supporters[0] ==
          pillar.piece_id);

  // Repair flow on the pillar (700 durability).
  REQUIRE(b.repair(pillar.piece_id, &inv) ==
          BuildError::AlreadyFullDurability);
  REQUIRE(b.damage(pillar.piece_id, -5.0).error ==
          BuildError::InvalidAmount);
  DamageResult hurt = b.damage(pillar.piece_id, 350.0);
  REQUIRE(hurt.error == BuildError::None);
  REQUIRE_FALSE(hurt.broken);
  auto costs = b.repair_costs(pillar.piece_id);
  REQUIRE(costs.size() == 2);
  REQUIRE(costs[0].item_id == "wood_plank");
  REQUIRE(costs[0].count == 2);  // ceil(3 * 0.5)
  REQUIRE(costs[1].item_id == "nail");
  REQUIRE(costs[1].count == 1);  // ceil(2 * 0.5)
  const std::int64_t plank_before = inv.count_of("wood_plank");
  REQUIRE(b.repair(pillar.piece_id, &inv) == BuildError::None);
  REQUIRE(inv.count_of("wood_plank") == plank_before - 2);
  REQUIRE(b.find_piece(pillar.piece_id)->durability == 700.0);

  // Break the pillar: the beam loses its only support and
  // falls in the cascade.
  DamageResult broke = b.damage(pillar.piece_id, 700.0);
  REQUIRE(broke.error == BuildError::None);
  REQUIRE(broke.broken);
  REQUIRE(broke.fallen_ids.size() == 1);
  REQUIRE(broke.fallen_ids[0] == beam.piece_id);
  REQUIRE_FALSE(b.find_piece(beam.piece_id)->standing);
  bool saw_falling = false;
  for (const auto& ev : broke.events)
    if (ev.kind ==
        ph::DestructionEventKind::ComponentFalling)
      saw_falling = true;
  REQUIRE(saw_falling);
  REQUIRE(b.damage(pillar.piece_id, 10.0).error ==
          BuildError::PieceNotStanding);
}

TEST_CASE("cabin full flow stability and bearing wall",
          "[building]") {
  Fixture f;
  Building b(f.reg, BuildingConfig{});
  auto terrain = flat_terrain();
  gp::Inventory inv = f.stocked(200, 200, 200);
  CabinIds ids = build_cabin(b, inv, terrain);
  REQUIRE(b.standing_count() == 15);
  // Exact material spend: plank 78, nail 47, stone 8.
  REQUIRE(inv.count_of("wood_plank") == 200 - 78);
  REQUIRE(inv.count_of("nail") == 200 - 47);
  REQUIRE(inv.count_of("stone") == 200 - 8);

  StabilityReport stab = b.stability();
  REQUIRE(stab.standing == 15);
  REQUIRE(stab.total == 15);
  REQUIRE(stab.score > 0.9);
  REQUIRE(stab.weakest_ratio > 0.0);
  REQUIRE(stab.weakest_ratio < 0.1);
  REQUIRE(stab.weakest_load_n > 0.0f);
  REQUIRE(stab.weakest_capacity_n > stab.weakest_load_n);

  // Determinism: identical rebuild, identical hash.
  Building b2(f.reg, BuildingConfig{});
  gp::Inventory inv2 = f.stocked(200, 200, 200);
  build_cabin(b2, inv2, terrain);
  REQUIRE(b2.state_hash() == b.state_hash());

  // Remove the east bearing wall (window + wall segments):
  // after the first segment the right roof still stands on
  // the second; after the second it falls, left roof stays.
  DemolishResult first = b.demolish(ids.east_wall[0], nullptr);
  REQUIRE(first.error == BuildError::None);
  REQUIRE(first.fallen_ids.empty());
  REQUIRE(b.find_piece(ids.roof_right)->standing);
  DemolishResult second = b.demolish(ids.east_wall[1], nullptr);
  REQUIRE(second.error == BuildError::None);
  REQUIRE(second.fallen_ids.size() == 1);
  REQUIRE(second.fallen_ids[0] == ids.roof_right);
  REQUIRE_FALSE(b.find_piece(ids.roof_right)->standing);
  REQUIRE(b.find_piece(ids.roof_left)->standing);
  bool saw_falling = false;
  for (const auto& ev : second.events)
    if (ev.kind ==
        ph::DestructionEventKind::ComponentFalling)
      for (std::uint32_t id : ev.node_ids)
        if (id == ids.roof_right) saw_falling = true;
  REQUIRE(saw_falling);
}

TEST_CASE("blueprint export totals preview place serialize",
          "[building]") {
  Fixture f;
  Building b(f.reg, BuildingConfig{});
  auto terrain = flat_terrain(24.0f);
  gp::Inventory inv = f.stocked(500, 500, 500);
  build_cabin(b, inv, terrain);

  Blueprint bp = export_blueprint(b, "cabin", {0, 0, 0}, 0.0f);
  REQUIRE(bp.pieces.size() == 15);
  BuildError err = BuildError::None;
  auto totals = blueprint_material_totals(bp, f.reg, &err);
  REQUIRE(err == BuildError::None);
  std::map<std::string, std::int64_t> by_id;
  for (const auto& t : totals) by_id[t.item_id] = t.count;
  REQUIRE(by_id["wood_plank"] == 78);
  REQUIRE(by_id["nail"] == 47);
  REQUIRE(by_id["stone"] == 8);

  // Text roundtrip.
  const std::string text = serialize_blueprint(bp);
  Blueprint parsed;
  REQUIRE(parse_blueprint(text, parsed) == BuildError::None);
  REQUIRE(parsed.name == "cabin");
  REQUIRE(parsed.pieces.size() == bp.pieces.size());
  for (std::size_t i = 0; i < bp.pieces.size(); ++i) {
    REQUIRE(parsed.pieces[i].def_id == bp.pieces[i].def_id);
    REQUIRE(std::fabs(parsed.pieces[i].rel_position.x -
                      bp.pieces[i].rel_position.x) < 1e-3f);
    REQUIRE(std::fabs(parsed.pieces[i].rel_yaw_deg -
                      bp.pieces[i].rel_yaw_deg) < 1e-3f);
  }
  Blueprint junk;
  REQUIRE(parse_blueprint("hello\n", junk) ==
          BuildError::InvalidBlueprint);
  REQUIRE(parse_blueprint("WFBLUEPRINT 1\nname x\n", junk) ==
          BuildError::InvalidBlueprint);
  REQUIRE(parse_blueprint(
              "WFBLUEPRINT 1\nname x\npiece wall_wood a b c d\n",
              junk) == BuildError::InvalidBlueprint);

  // Preview at a rotated offset: all green, building and
  // inventory untouched.
  const std::uint64_t hash_before = b.state_hash();
  BlueprintPreview prev = preview_blueprint(
      b, f.reg, bp, {12.0f, 0.0f, 12.0f}, 90.0f, &terrain);
  REQUIRE(prev.all_valid);
  REQUIRE(prev.per_piece.size() == 15);
  for (const auto& p : prev.per_piece) REQUIRE(p.valid);
  REQUIRE(b.state_hash() == hash_before);

  // Place the blueprint there: all-or-nothing, exact spend.
  gp::Inventory inv2 = f.stocked(200, 200, 200);
  BlueprintPlaceResult placed = place_blueprint(
      b, f.reg, bp, {12.0f, 0.0f, 12.0f}, 90.0f, &inv2,
      &terrain);
  REQUIRE(placed.error == BuildError::None);
  REQUIRE(placed.piece_ids.size() == 15);
  REQUIRE(b.standing_count() == 30);
  REQUIRE(inv2.count_of("wood_plank") == 200 - 78);
  REQUIRE(inv2.count_of("nail") == 200 - 47);
  REQUIRE(inv2.count_of("stone") == 200 - 8);

  // Insufficient materials: nothing placed, nothing spent.
  Building empty_b(f.reg, BuildingConfig{});
  gp::Inventory poor = f.stocked(10, 10, 10);
  BlueprintPlaceResult denied = place_blueprint(
      empty_b, f.reg, bp, {0, 0, 0}, 0.0f, &poor, &terrain);
  REQUIRE(denied.error == BuildError::InsufficientMaterials);
  REQUIRE_FALSE(denied.shortfall.empty());
  REQUIRE(empty_b.standing_count() == 0);
  REQUIRE(poor.count_of("wood_plank") == 10);

  // Red preview: a blueprint with a floating wall reports
  // that piece red with a named reason; original untouched.
  Blueprint bad_bp;
  bad_bp.name = "bad";
  bad_bp.pieces.push_back(
      {"foundation_wood", {0.0f, 0.25f, 0.0f}, 0.0f});
  bad_bp.pieces.push_back(
      {"wall_wood", {5.0f, 5.0f, 5.0f}, 0.0f});
  BlueprintPreview bad_prev = preview_blueprint(
      empty_b, f.reg, bad_bp, {0, 0, 0}, 0.0f, &terrain);
  REQUIRE_FALSE(bad_prev.all_valid);
  REQUIRE(bad_prev.per_piece[0].valid);
  REQUIRE_FALSE(bad_prev.per_piece[1].valid);
  REQUIRE(bad_prev.per_piece[1].error ==
          BuildError::Unsupported);
  REQUIRE(empty_b.standing_count() == 0);
  BlueprintPlaceResult bad_place = place_blueprint(
      empty_b, f.reg, bad_bp, {0, 0, 0}, 0.0f, nullptr,
      &terrain);
  REQUIRE(bad_place.error == BuildError::Unsupported);
  REQUIRE(bad_place.failing_index == 1);
  REQUIRE(empty_b.standing_count() == 0);

  // Empty blueprint rejected.
  Blueprint empty_bp;
  REQUIRE(place_blueprint(empty_b, f.reg, empty_bp, {0, 0, 0},
                          0.0f, nullptr, &terrain)
              .error == BuildError::InvalidBlueprint);
}
