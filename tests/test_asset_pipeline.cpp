// Asset pipeline validation tests (2026-12-25). In-memory
// data only; no real file-format import or package writing.
#include "catch_amalgamated.hpp"

#include <cmath>

#include "weftforge/assets/asset_pipeline.h"

using namespace wf::assetpipe;

namespace {
MeshData quad_mesh() {
  MeshData m;
  m.positions = {{0, 0, 0}, {1, 0, 0}, {1, 1, 0}, {0, 1, 0}};
  m.indices = {0, 1, 2, 0, 2, 3};
  m.normals.assign(4, {0, 0, 1});
  m.uvs = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
  return m;
}
AssetRecord rec(const char* id, std::vector<std::string> deps = {}) {
  AssetRecord r;
  r.id = id;
  r.kind = "mesh";
  r.source = "authored in-house";
  r.license = "MITNC-1.0";
  r.dependencies = std::move(deps);
  r.size_bytes = 100;
  return r;
}
}  // namespace

TEST_CASE("mesh validator clean and defect detection", "[assetpipe]") {
  auto clean = validate_mesh(quad_mesh());
  REQUIRE(clean.report.ok());
  REQUIRE(clean.report.issues.empty());
  REQUIRE(clean.triangles == 2);
  REQUIRE(clean.has_bounds);
  REQUIRE(clean.bounds_max[0] == 1.0f);
  REQUIRE(clean.bounds_max[1] == 1.0f);

  MeshData empty;
  REQUIRE(validate_mesh(empty).report.has("EmptyMesh"));

  MeshData m = quad_mesh();
  m.indices.push_back(99);
  auto r = validate_mesh(m);
  REQUIRE(r.report.has("IndexOutOfRange"));
  REQUIRE(r.report.has("IndexCountNotMultipleOf3"));
  REQUIRE(!r.report.ok());

  MeshData deg = quad_mesh();
  deg.positions[1] = deg.positions[0];  // collapse first triangle
  auto rd = validate_mesh(deg);
  REQUIRE(rd.degenerate >= 1);
  REQUIRE(rd.report.has("DegenerateTriangle"));
  REQUIRE(rd.report.ok());  // warning, not error

  MeshData bare = quad_mesh();
  bare.normals.clear();
  bare.uvs.clear();
  auto rb = validate_mesh(bare);
  REQUIRE(rb.report.has("MissingNormals"));
  REQUIRE(rb.report.has("MissingUvs"));

  MeshData mismatch = quad_mesh();
  mismatch.normals.pop_back();
  REQUIRE(validate_mesh(mismatch).report.has("NormalCountMismatch"));

  MeshData nan_mesh = quad_mesh();
  nan_mesh.positions[0][0] =
      static_cast<float>(std::nan(""));
  REQUIRE(validate_mesh(nan_mesh).report.has("NonFiniteVertex"));

  MeshBudget tight;
  tight.warn_triangles = 1;
  tight.max_triangles = 1;
  REQUIRE(validate_mesh(quad_mesh(), tight)
              .report.has("TriBudgetExceeded"));
  tight.max_triangles = 100;
  auto rw = validate_mesh(quad_mesh(), tight);
  REQUIRE(rw.report.has("TriBudgetWarning"));
  REQUIRE(rw.report.ok());
}

TEST_CASE("texture validator pot channels dimensions", "[assetpipe]") {
  TextureDesc good;
  good.width = 512; good.height = 256;
  good.format = TextureFormat::RGBA8;
  good.declared_channels = 4;
  REQUIRE(validate_texture(good).ok());
  REQUIRE(validate_texture(good).issues.empty());

  TextureDesc npot = good;
  npot.width = 500;
  auto r = validate_texture(npot);
  REQUIRE(r.has("NonPowerOfTwo"));
  REQUIRE(r.ok());  // warning unless required
  npot.require_pot = true;
  REQUIRE(!validate_texture(npot).ok());
  TextureDesc bc7 = npot;
  bc7.require_pot = false;
  bc7.format = TextureFormat::BC7;
  REQUIRE(!validate_texture(bc7).ok());  // compressed needs POT

  TextureDesc mismatch = good;
  mismatch.declared_channels = 3;
  REQUIRE(validate_texture(mismatch).has("ChannelMismatch"));

  TextureDesc zero;
  auto rz = validate_texture(zero);
  REQUIRE(rz.has("ZeroDimension"));
  REQUIRE(rz.has("UnknownFormat"));

  TextureDesc huge = good;
  huge.width = 32768; huge.height = 32768;
  REQUIRE(validate_texture(huge).has("DimensionTooLarge"));
  TextureDesc large = good;
  large.width = 8192; large.height = 8192;
  auto rl = validate_texture(large);
  REQUIRE(rl.has("DimensionLarge"));
  REQUIRE(rl.ok());
}

TEST_CASE("audio validator rate channels clipping silence", "[assetpipe]") {
  AudioDesc good;
  good.sample_rate = 48000;
  good.channels = 2;
  for (int i = 0; i < 48000; ++i) {
    float s = 0.5f * std::sin(6.2831853f * 440.0f * i / 48000.0f);
    good.samples.push_back(s);
    good.samples.push_back(s);
  }
  auto r = validate_audio(good);
  REQUIRE(r.report.ok());
  REQUIRE(r.report.issues.empty());
  REQUIRE(std::fabs(r.duration_s - 1.0) < 1e-9);
  REQUIRE(r.clipped == 0);

  AudioDesc bad = good;
  bad.sample_rate = 12345;
  bad.channels = 3;
  auto rb = validate_audio(bad);
  REQUIRE(rb.report.has("UnsupportedSampleRate"));
  REQUIRE(rb.report.has("UnsupportedChannelCount"));

  AudioDesc clip;
  clip.sample_rate = 44100;
  clip.channels = 1;
  clip.samples = {0.0f, 1.0f, -1.0f, 0.5f, 1.2f};
  auto rc = validate_audio(clip);
  REQUIRE(rc.clipped == 3);
  REQUIRE(rc.report.has("Clipping"));

  AudioDesc silent;
  silent.sample_rate = 48000;
  silent.channels = 1;
  silent.samples.assign(4800, 0.0f);
  REQUIRE(validate_audio(silent).report.has("NearSilent"));

  AudioDesc dc;
  dc.sample_rate = 48000;
  dc.channels = 1;
  dc.samples.assign(4800, 0.2f);
  REQUIRE(validate_audio(dc).report.has("DcOffset"));

  AudioDesc partial;
  partial.sample_rate = 48000;
  partial.channels = 2;
  partial.samples = {0.1f, 0.2f, 0.3f};
  REQUIRE(validate_audio(partial).report.has("PartialFrame"));

  AudioDesc empty;
  empty.sample_rate = 48000;
  empty.channels = 2;
  REQUIRE(validate_audio(empty).report.has("EmptyAudio"));
}

TEST_CASE("registry closure missing cycle deterministic order",
          "[assetpipe]") {
  AssetRegistry reg;
  REQUIRE(reg.add(rec("mesh/hero", {"tex/hero", "mat/hero"})) ==
          PipeError::None);
  REQUIRE(reg.add(rec("tex/hero")) == PipeError::None);
  REQUIRE(reg.add(rec("mat/hero", {"tex/hero"})) == PipeError::None);
  REQUIRE(reg.add(rec("mesh/hero")) == PipeError::DuplicateAsset);
  REQUIRE(reg.add(rec("")) == PipeError::EmptyAssetId);

  auto c = reg.closure({"mesh/hero"});
  REQUIRE(c.error == PipeError::None);
  // Dependencies before dependents, each once.
  REQUIRE(c.order ==
          std::vector<std::string>({"tex/hero", "mat/hero", "mesh/hero"}));

  auto missing = reg.closure({"mesh/ghost"});
  REQUIRE(missing.error == PipeError::MissingDependency);
  REQUIRE(missing.detail == "mesh/ghost");
  REQUIRE(missing.order.empty());

  AssetRegistry cyclic;
  REQUIRE(cyclic.add(rec("a", {"b"})) == PipeError::None);
  REQUIRE(cyclic.add(rec("b", {"c"})) == PipeError::None);
  REQUIRE(cyclic.add(rec("c", {"a"})) == PipeError::None);
  auto cyc = cyclic.closure({"a"});
  REQUIRE(cyc.error == PipeError::DependencyCycle);
  REQUIRE(cyc.detail == "a->b->c->a");
}

TEST_CASE("license gate blocks manifest, clean manifest hashes",
          "[assetpipe]") {
  AssetRegistry reg;
  AssetRecord hero = rec("mesh/hero", {"tex/hero"});
  hero.size_bytes = 1000;
  hero.content_hash = "deadbeefcafe0001";
  AssetRecord tex = rec("tex/hero");
  tex.kind = "texture";
  tex.size_bytes = 500;
  tex.license.clear();  // unknown rights
  REQUIRE(reg.add(hero) == PipeError::None);
  REQUIRE(reg.add(tex) == PipeError::None);

  auto blocked = reg.build_manifest({"mesh/hero"});
  REQUIRE(blocked.error == PipeError::LicenseIncomplete);
  REQUIRE(blocked.detail == "tex/hero");
  REQUIRE(blocked.entries.empty());  // blocked: no partial manifest

  AssetRegistry clean;
  tex.license = "CC0-1.0";
  tex.source = "polyhaven (CC0)";
  REQUIRE(clean.add(hero) == PipeError::None);
  REQUIRE(clean.add(tex) == PipeError::None);
  auto m = clean.build_manifest({"mesh/hero"});
  REQUIRE(m.error == PipeError::None);
  REQUIRE(m.entries.size() == 2);
  REQUIRE(m.entries[0].id == "tex/hero");   // dependency first
  REQUIRE(m.entries[1].id == "mesh/hero");
  REQUIRE(m.entries[1].hash == "deadbeefcafe0001");  // caller hash kept
  REQUIRE(m.entries[0].hash.size() == 16);           // derived hash
  REQUIRE(m.total_bytes == 1500);
  REQUIRE(m.manifest_hash.size() == 16);
  // Deterministic: same registry, same manifest hash.
  auto m2 = clean.build_manifest({"mesh/hero"});
  REQUIRE(m2.manifest_hash == m.manifest_hash);

  // Missing source also blocks, named.
  AssetRegistry nosrc;
  AssetRecord orphan = rec("mesh/orphan");
  orphan.source.clear();
  REQUIRE(nosrc.add(orphan) == PipeError::None);
  auto b2 = nosrc.build_manifest({"mesh/orphan"});
  REQUIRE(b2.error == PipeError::LicenseIncomplete);
  REQUIRE(b2.detail == "mesh/orphan");
  // Missing dependency blocks before license check.
  auto b3 = clean.build_manifest({"mesh/nope"});
  REQUIRE(b3.error == PipeError::MissingDependency);
}
