// Save versioning CPU-layer tests (2026-12-25).
// In-memory store only; no filesystem/cloud, thumbnail
// is a text placeholder, CRC is not authentication.
#include "catch_amalgamated.hpp"

#include <cstring>

#include "weftforge/physics/terrain_collision.h"
#include "weftforge/world/save_versioning.h"

using namespace wf;
using namespace wf::world;

namespace {
SaveValue profile_v1() {
  SaveObject o;
  o["hp"] = SaveValue(73.5);
  o["legacy_flag"] = SaveValue(true);
  o["player_name"] = SaveValue("wanderer");
  o["mod_custom_field"] = SaveValue(std::int64_t{12345});
  SaveArray inv;
  inv.push_back(SaveValue("knife"));
  inv.push_back(SaveValue(std::int64_t{3}));
  o["inventory"] = SaveValue(std::move(inv));
  return SaveValue(std::move(o));
}
}  // namespace

TEST_CASE("migration chain v1 to v3 preserves unknown", "[save]") {
  MigrationChain chain = player_profile_migrations();
  SaveValue v1 = profile_v1();
  auto r = chain.migrate(v1, 1, 3);
  REQUIRE(r.ok());
  const SaveValue* health = r.doc.find("health");
  REQUIRE(health != nullptr);
  REQUIRE(std::get<double>(health->v) == 73.5);
  REQUIRE(r.doc.find("hp") == nullptr);
  REQUIRE(r.doc.find("legacy_flag") == nullptr);
  REQUIRE(std::get<double>(r.doc.find("stamina")->v) == 100.0);
  REQUIRE(r.doc.find("settings") != nullptr);
  // Unknown / mod fields survive untouched.
  REQUIRE(std::get<std::int64_t>(
              r.doc.find("mod_custom_field")->v) == 12345);
  REQUIRE(std::get<std::string>(r.doc.find("player_name")->v) ==
          "wanderer");
  // Original document untouched by migration.
  REQUIRE(v1.find("hp") != nullptr);
  REQUIRE(v1.find("health") == nullptr);
  // Same-version migrate is identity.
  auto same = chain.migrate(r.doc, 3, 3);
  REQUIRE(same.ok());
  REQUIRE(save_equal(same.doc, r.doc));
}

TEST_CASE("migration failures are named and non-destructive",
          "[save]") {
  MigrationChain chain = player_profile_migrations();
  SaveObject no_hp;
  no_hp["player_name"] = SaveValue("x");
  auto r = chain.migrate(SaveValue(no_hp), 1, 3);
  REQUIRE(r.error == SaveError::MigrationFailed);
  REQUIRE(r.reason.find("missing hp") != std::string::npos);
  // Missing step.
  MigrationChain partial;
  partial.add(1, [](SaveObject&, std::string&) { return true; });
  auto r2 = partial.migrate(profile_v1(), 1, 3);
  REQUIRE(r2.error == SaveError::MissingMigrationStep);
  // Downgrade rejected.
  auto r3 = chain.migrate(profile_v1(), 3, 1);
  REQUIRE(r3.error == SaveError::UnsupportedVersion);
  // Non-object rejected.
  auto r4 = chain.migrate(SaveValue(std::int64_t{7}), 1, 3);
  REQUIRE(r4.error == SaveError::NotAnObject);
}

TEST_CASE("envelope roundtrip and tamper rejection", "[save]") {
  SaveValue doc = profile_v1();
  std::string bytes = pack_save(1, doc);
  UnpackedSave u = unpack_save(bytes);
  REQUIRE(u.ok());
  REQUIRE(u.version == 1);
  REQUIRE(save_equal(u.doc, doc));
  // Deterministic packing.
  REQUIRE(pack_save(1, doc) == bytes);
  // Tampered payload byte -> CRC mismatch.
  std::string tampered = bytes;
  tampered.back() ^= 0x01;
  REQUIRE(unpack_save(tampered).error == SaveError::CrcMismatch);
  // Truncation and trailing garbage.
  REQUIRE(unpack_save(bytes.substr(0, 10)).error ==
          SaveError::Truncated);
  REQUIRE(unpack_save(bytes + "x").error ==
          SaveError::LengthMismatch);
  // Bad magic.
  std::string bad = bytes;
  bad[0] = 'X';
  REQUIRE(unpack_save(bad).error == SaveError::BadMagic);
  // Future version rejected by name.
  std::string future = pack_save(kSaveDocCurrentVersion + 1, doc);
  REQUIRE(unpack_save(future).error ==
          SaveError::UnsupportedVersion);
  // Full path: pack v1, unpack, migrate, repack v3.
  MigrationChain chain = player_profile_migrations();
  auto migrated = chain.migrate(u.doc, u.version,
                                kSaveDocCurrentVersion);
  REQUIRE(migrated.ok());
  UnpackedSave u3 =
      unpack_save(pack_save(3, migrated.doc));
  REQUIRE(u3.ok());
  REQUIRE(save_equal(u3.doc, migrated.doc));
}

TEST_CASE("slots validate rotate and keep newest", "[save]") {
  SlotManager slots(3);
  SlotMeta meta;
  meta.saved_at_unix = 1766620800;
  meta.play_seconds = 3600.0;
  meta.label = "camp";
  std::string good = pack_save(3, profile_v1());
  REQUIRE(slots.save("slot_1", good, meta) == SaveError::None);
  auto loaded = slots.load("slot_1");
  REQUIRE(loaded.ok());
  REQUIRE(loaded.bytes == good);
  REQUIRE(loaded.meta.label == "camp");
  REQUIRE(loaded.meta.schema_version == 3);
  REQUIRE(loaded.meta.thumbnail_desc.find("placeholder") !=
          std::string::npos);
  // Corrupt payload rejected, good slot not overwritten.
  std::string corrupt = good;
  corrupt.back() ^= 0x40;
  REQUIRE(slots.save("slot_1", corrupt, meta) ==
          SaveError::CrcMismatch);
  REQUIRE(slots.load("slot_1").bytes == good);
  // Invalid names and missing slot named.
  REQUIRE(slots.save("../evil", good, meta) ==
          SaveError::InvalidSlotName);
  REQUIRE(slots.load("nope").error == SaveError::SlotNotFound);
  // Autosave rotation: 5 saves into capacity 3, newest
  // kept, slots cycle, list is newest-first.
  std::string written;
  for (int i = 0; i < 5; ++i) {
    SaveObject o;
    o["n"] = SaveValue(std::int64_t{i});
    SlotMeta m;
    m.label = "auto" + std::to_string(i);
    REQUIRE(slots.save_autosave(pack_save(3, SaveValue(o)), m,
                                &written) == SaveError::None);
  }
  REQUIRE(written == "auto_1");  // 0,1,2,0,1
  auto latest = slots.latest_autosave();
  REQUIRE(latest.has_value());
  REQUIRE(latest->label == "auto4");
  auto all = slots.list();
  REQUIRE(all.size() == 4);  // slot_1 + 3 autosaves
  REQUIRE(all.front().label == "auto4");
  // Stored corruption caught on load.
  REQUIRE(slots.corrupt_for_test("slot_1"));
  REQUIRE(slots.load("slot_1").error == SaveError::CrcMismatch);
}

TEST_CASE("terrain diff stores only dug cells bitwise", "[save]") {
  const std::int32_t n = 41;
  std::vector<float> base(static_cast<std::size_t>(n) * n, 1.0f);
  physics::HeightfieldGrid grid({0, 0, 0}, 1.0f, n, n, base);
  auto dirty = grid.apply_brush(20.0f, 20.0f, 3.0f, -1.5f);
  REQUIRE(dirty.any);
  auto diff = make_terrain_diff(n, n, base, grid.heights());
  REQUIRE(diff.has_value());
  REQUIRE_FALSE(diff->entries.empty());
  REQUIRE(diff->entries.size() < base.size() / 10);
  auto applied = apply_terrain_diff(n, n, base, *diff);
  REQUIRE(applied.ok());
  REQUIRE(applied.heights.size() == grid.heights().size());
  REQUIRE(std::memcmp(applied.heights.data(),
                      grid.heights().data(),
                      base.size() * sizeof(float)) == 0);
  // Through SaveValue + envelope, still bitwise.
  SaveObject doc;
  doc["terrain"] = terrain_diff_to_value(*diff);
  UnpackedSave u = unpack_save(pack_save(3, SaveValue(doc)));
  REQUIRE(u.ok());
  auto diff2 = terrain_diff_from_value(*u.doc.find("terrain"));
  REQUIRE(diff2.has_value());
  auto applied2 = apply_terrain_diff(n, n, base, *diff2);
  REQUIRE(applied2.ok());
  REQUIRE(std::memcmp(applied2.heights.data(),
                      grid.heights().data(),
                      base.size() * sizeof(float)) == 0);
  // Shape/index rejection.
  REQUIRE(apply_terrain_diff(n - 1, n, base, *diff).error ==
          SaveError::DiffShapeMismatch);
  TerrainDiff bad = *diff;
  bad.entries.push_back(
      {static_cast<std::uint32_t>(base.size()) + 5, 0.0f});
  REQUIRE(apply_terrain_diff(n, n, base, bad).error ==
          SaveError::DiffIndexOutOfRange);
  REQUIRE_FALSE(make_terrain_diff(n, n, base, {1.0f}).has_value());
}
