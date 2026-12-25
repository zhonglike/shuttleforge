// M10+/M11+ advance ninth-cut tests (2026-12-25):
// audio-master clock sync model, formal-asset licence
// gate, AICL script-package manifests. CPU software
// layer only; no audio device / vsync / GPU verified,
// and no formal asset exists -- every test asset here
// is synthetic, marked synthetic where the gate is
// concerned, and formal_assets_present stays 0.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "weftforge/framework/aicl_package.h"
#include "weftforge/render/m8_m11_advance9.h"

using namespace wf::framework;
using namespace wf::milestone;

namespace {

// Unique temp dir for gate fixture files; removed on
// destruction. Fixture bytes are synthetic test data.
struct TempDir {
  std::filesystem::path dir;
  TempDir() {
    dir = std::filesystem::temp_directory_path() /
          "wf_advance9_gate_fixtures";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
  }
  ~TempDir() {
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
  }
  std::string write(const std::string& name,
                    const std::string& bytes) const {
    const std::filesystem::path p = dir / name;
    std::ofstream out(p, std::ios::binary);
    out << bytes;
    out.close();
    return p.string();
  }
  std::string path(const std::string& name) const {
    return (dir / name).string();
  }
};

// A toy requirement that is NOT a Diamond Beach formal
// asset: it exists only to prove the gate's counting
// logic on fixture files without ever registering a
// synthetic file as a formal asset.
std::vector<FormalAssetRequirement> toy_requirements() {
  return {{"toy_fixture", "gate logic fixture (not formal)",
           "glb", 1000, 512, 2, AssetLicenceRoute::DownloadCc0,
           true, "REQUIRED_NOT_PRESENT", "test fixture only"}};
}
FormalAssetCandidate toy_candidate(const TempDir& tmp,
                                   const std::string& asset_bytes) {
  FormalAssetCandidate c;
  c.requirement_id = "toy_fixture";
  c.asset_path = tmp.path("toy.glb");
  c.licence_path = tmp.path("toy.LICENCE.txt");
  c.declared_sha256_hex = formal_asset_sha256_hex(asset_bytes);
  c.format = "glb";
  c.triangles = 500;
  c.texture_px = 256;
  c.lod_levels = 2;
  c.route = AssetLicenceRoute::DownloadCc0;
  c.synthetic = false;  // toy requirement, not a formal asset
  return c;
}

AiclPackageManifest pkg(const std::string& name,
                        const std::string& version) {
  AiclPackageManifest m;
  m.name = name;
  m.version = version;
  return m;
}
std::string hash64(char c) { return std::string(64, c); }

}  // namespace

// =========================== M10 ==========================
TEST_CASE("M10 audio clock config refusals are named",
          "[m10][advance9]") {
  AudioSyncConfig cfg;
  cfg.sample_rate = 0.0;
  REQUIRE(AudioClockSync(cfg).error() ==
          "AUDIO_SYNC_SAMPLE_RATE_INVALID");
  cfg = {};
  cfg.sample_rate = -48000.0;
  REQUIRE_FALSE(AudioClockSync(cfg).ok());
  cfg = {};
  cfg.fps = 0.0;
  REQUIRE(AudioClockSync(cfg).error() ==
          "AUDIO_SYNC_FPS_INVALID");
  cfg = {};
  cfg.fps = -24.0;
  REQUIRE_FALSE(AudioClockSync(cfg).ok());
  cfg = {};
  cfg.drift_ppm = 2.0e6;
  REQUIRE(AudioClockSync(cfg).error() ==
          "AUDIO_SYNC_DRIFT_INVALID");
  cfg = {};
  cfg.trim_threshold_frames = 0.5;
  cfg.hard_threshold_frames = 0.5;
  REQUIRE(AudioClockSync(cfg).error() ==
          "AUDIO_SYNC_THRESHOLD_INVALID");
  REQUIRE(AudioClockSync().ok());
  REQUIRE(AudioClockSync().samples_per_frame() == 2000.0);
}

TEST_CASE("M10 frame_at aligns PTS to audio sample count",
          "[m10][advance9]") {
  AudioClockSync sync;  // 48 kHz, 24 fps -> 2000 samples/frame
  AudioSyncSample s = sync.frame_at(0);
  REQUIRE(s.ok());
  REQUIRE(s.frame == 0);
  REQUIRE(s.phase_error_samples == 0.0);
  s = sync.frame_at(2000);
  REQUIRE(s.frame == 1);
  REQUIRE(s.phase_error_samples == 0.0);
  // 2500 samples = frame 1.25: due frame 1, a quarter
  // frame (500 samples = 10.4167 ms) past its boundary.
  s = sync.frame_at(2500);
  REQUIRE(s.frame == 1);
  REQUIRE(s.phase_error_samples == Catch::Approx(500.0));
  REQUIRE(s.phase_error_ms == Catch::Approx(500.0 / 48.0));
  // 3900 samples = frame 1.95: nearest boundary is frame
  // 2, phase error -0.05 frame = -100 samples.
  s = sync.frame_at(3900);
  REQUIRE(s.frame == 1);
  REQUIRE(s.phase_error_samples == Catch::Approx(-100.0));
  s = sync.frame_at(-1);
  REQUIRE_FALSE(s.ok());
  REQUIRE(s.error == "AUDIO_SYNC_SAMPLE_POSITION_NEGATIVE");
}

TEST_CASE("M10 present decisions present drop repeat trim",
          "[m10][advance9]") {
  AudioClockSync sync;
  AudioSyncSample s = sync.present(0);
  REQUIRE(s.decision == AudioSyncDecision::Present);
  REQUIRE(s.frame == 0);
  s = sync.present(2000);
  REQUIRE(s.decision == AudioSyncDecision::Present);
  REQUIRE(s.frame == 1);
  // Audio jumps to frame 5.75 while frame 2 is due:
  // drop 3 stale frames, present 5.
  s = sync.present(5 * 2000 + 1500);
  REQUIRE(s.decision == AudioSyncDecision::DropFrame);
  REQUIRE(std::string(audio_sync_decision_name(s.decision)) ==
          "DROP_FRAME");
  REQUIRE(s.frame == 5);
  REQUIRE(s.dropped_frames == 3);
  REQUIRE(sync.total_dropped() == 3);
  REQUIRE(sync.next_frame() == 6);

  AudioClockSync ahead;
  REQUIRE(ahead.present(0).frame == 0);
  // Audio barely moved (frame 0.05) but frame 1 is due:
  // more than half a frame ahead -> repeat frame 0.
  s = ahead.present(100);
  REQUIRE(s.decision == AudioSyncDecision::RepeatFrame);
  REQUIRE(s.frame == 0);
  REQUIRE(ahead.next_frame() == 1);
  REQUIRE(ahead.total_repeated() == 1);
  s = ahead.present(2000);
  REQUIRE(s.decision == AudioSyncDecision::Present);
  REQUIRE(s.frame == 1);

  AudioClockSync trim;
  REQUIRE(trim.present(0).frame == 0);
  // Frame 1.3 with frame 1 due: inside the hard band,
  // outside the trim band -> present 1, speed up 3%.
  s = trim.present(2600);
  REQUIRE(s.decision == AudioSyncDecision::RateTrim);
  REQUIRE(s.frame == 1);
  REQUIRE(s.suggested_rate_factor == Catch::Approx(1.03));
  // Frame 1.7 with frame 2 due: 0.3 ahead -> slow down.
  s = trim.present(3400);
  REQUIRE(s.decision == AudioSyncDecision::RateTrim);
  REQUIRE(s.frame == 2);
  REQUIRE(s.suggested_rate_factor == Catch::Approx(0.97));
  // Late within the due frame (error 0.75, nothing to
  // drop): rate trim, factor clamped at +5%.
  s = trim.present(3 * 2000 + 1500);
  REQUIRE(s.decision == AudioSyncDecision::RateTrim);
  REQUIRE(s.frame == 3);
  REQUIRE(s.suggested_rate_factor == Catch::Approx(1.05));
}

TEST_CASE("M10 present refuses regression, state kept",
          "[m10][advance9]") {
  AudioClockSync sync;
  REQUIRE(sync.present(4000).ok());  // drops to frame 2
  const std::int64_t next = sync.next_frame();
  AudioSyncSample s = sync.present(2000);
  REQUIRE_FALSE(s.ok());
  REQUIRE(s.error == "AUDIO_SYNC_SAMPLE_POSITION_REGRESSED");
  REQUIRE(sync.next_frame() == next);
  s = sync.present(-2000);
  REQUIRE(s.error == "AUDIO_SYNC_SAMPLE_POSITION_NEGATIVE");
  REQUIRE(sync.next_frame() == next);
}

TEST_CASE("M10 drift model shifts position, replay hashes",
          "[m10][advance9]") {
  // +100 ppm fast audio clock for one counted hour:
  // true media time is slightly less than one hour, so
  // the due frame is below the nominal 86400.
  AudioSyncConfig cfg;
  cfg.drift_ppm = 100.0;
  AudioClockSync drifted(cfg);
  const std::int64_t hour = 48000LL * 3600;
  REQUIRE(AudioClockSync().frame_at(hour).frame == 86400);
  REQUIRE(drifted.frame_at(hour).frame == 86391);
  REQUIRE(drifted.frame_at(hour).position_frames <
          86400.0);

  std::vector<std::int64_t> positions;
  for (int i = 0; i < 60; ++i)
    positions.push_back(i * 2000 + (i % 3) * 137);
  AudioSyncConfig plain;
  const AudioSyncReplayResult a =
      replay_audio_sync(plain, positions);
  const AudioSyncReplayResult b =
      replay_audio_sync(plain, positions);
  REQUIRE(a.ok());
  REQUIRE(a.hash == b.hash);
  REQUIRE(a.frames == b.frames);
  REQUIRE(a.decisions == b.decisions);
  AudioSyncConfig shifted = plain;
  shifted.drift_ppm = 500.0;
  const AudioSyncReplayResult c =
      replay_audio_sync(shifted, positions);
  REQUIRE(c.ok());
  REQUIRE(c.hash != a.hash);
  // Bad sequence is named, not hashed over.
  const AudioSyncReplayResult bad =
      replay_audio_sync(plain, {2000, 1000});
  REQUIRE_FALSE(bad.ok());
  REQUIRE(bad.error ==
          "AUDIO_SYNC_SAMPLE_POSITION_REGRESSED");
}

// =========================== M11 ==========================
TEST_CASE("M11 gate sha256 matches standard vectors",
          "[m11][advance9]") {
  REQUIRE(formal_asset_sha256_hex(std::string("abc")) ==
          "ba7816bf8f01cfea414140de5dae2223b00361a396177a"
          "9cb410ff61f20015ad");
  REQUIRE(formal_asset_sha256_hex(std::string()) ==
          "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934"
          "ca495991b7852b855");
  REQUIRE(formal_gate_is_sha256_hex(hash64('a')));
  REQUIRE_FALSE(formal_gate_is_sha256_hex(hash64('A')));
  REQUIRE_FALSE(formal_gate_is_sha256_hex("abc"));
}

TEST_CASE("M11 synthetic candidate refused, formal stays 0",
          "[m11][advance9]") {
  TempDir tmp;
  const std::string asset_bytes = "synthetic placeholder";
  tmp.write("ice.glb", asset_bytes);
  tmp.write("ice.LICENCE.txt", "CC0 (fixture text)");
  FormalAssetGate gate;  // Diamond Beach list, fs reader
  REQUIRE(gate.ok());
  REQUIRE(gate.requirements().size() == 10);
  REQUIRE(gate.present_count() == 0);
  // Even a candidate that satisfies every other check
  // (id, route, format, spec, licence file, sha) is
  // refused when marked synthetic.
  FormalAssetCandidate c;
  c.requirement_id = "ice_chunk_hero";
  c.asset_path = tmp.path("ice.glb");
  c.licence_path = tmp.path("ice.LICENCE.txt");
  c.declared_sha256_hex = formal_asset_sha256_hex(asset_bytes);
  c.format = "glb";
  c.triangles = 1000;
  c.texture_px = 1024;
  c.lod_levels = 3;
  c.route = AssetLicenceRoute::DownloadCc0;
  c.synthetic = true;
  REQUIRE(gate.register_candidate(c) ==
          "SYNTHETIC_NOT_FORMAL:ice_chunk_hero");
  REQUIRE(gate.present_count() == 0);
  REQUIRE(formal_assets_present(gate.requirements()) == 0);
  REQUIRE_FALSE(gate.is_present("ice_chunk_hero"));
  REQUIRE(gate.registrations().empty());
}

TEST_CASE("M11 gate named refusals leave present unchanged",
          "[m11][advance9]") {
  TempDir tmp;
  const std::string asset_bytes = "fixture asset bytes";
  tmp.write("toy.glb", asset_bytes);
  tmp.write("toy.LICENCE.txt", "fixture licence text");
  tmp.write("empty.txt", "");
  FormalAssetGate gate(toy_requirements());
  REQUIRE(gate.ok());
  auto refuse = [&gate](const FormalAssetCandidate& c,
                        const std::string& expected) {
    REQUIRE(gate.register_candidate(c) == expected);
    REQUIRE(gate.present_count() == 0);
    REQUIRE(gate.registrations().empty());
  };
  FormalAssetCandidate c = toy_candidate(tmp, asset_bytes);
  c.requirement_id = "nope";
  refuse(c, "FORMAL_GATE_REQUIREMENT_UNKNOWN:nope");
  c = toy_candidate(tmp, asset_bytes);
  c.route = AssetLicenceRoute::Commission;
  refuse(c, "FORMAL_GATE_LICENCE_ROUTE_MISMATCH:toy_fixture"
            ":expected=DOWNLOAD_CC0:got=COMMISSION");
  c = toy_candidate(tmp, asset_bytes);
  c.format = "png";
  refuse(c, "FORMAL_GATE_FORMAT_MISMATCH:toy_fixture"
            ":expected=glb:got=png");
  c = toy_candidate(tmp, asset_bytes);
  c.triangles = 0;
  refuse(c, "FORMAL_GATE_TRIANGLES_MISSING:toy_fixture");
  c = toy_candidate(tmp, asset_bytes);
  c.triangles = 1001;
  refuse(c, "FORMAL_GATE_TRIANGLE_BUDGET_EXCEEDED:toy_fixture");
  c = toy_candidate(tmp, asset_bytes);
  c.texture_px = 0;
  refuse(c, "FORMAL_GATE_TEXTURE_MISSING:toy_fixture");
  c = toy_candidate(tmp, asset_bytes);
  c.texture_px = 513;
  refuse(c, "FORMAL_GATE_TEXTURE_BUDGET_EXCEEDED:toy_fixture");
  c = toy_candidate(tmp, asset_bytes);
  c.lod_levels = 1;
  refuse(c, "FORMAL_GATE_LOD_INSUFFICIENT:toy_fixture");
  c = toy_candidate(tmp, asset_bytes);
  c.declared_sha256_hex = "not-a-digest";
  refuse(c, "FORMAL_GATE_SHA256_DECLARED_INVALID:toy_fixture");
  c = toy_candidate(tmp, asset_bytes);
  c.licence_path = tmp.path("missing.LICENCE.txt");
  refuse(c, "FORMAL_GATE_LICENCE_FILE_MISSING:" +
                tmp.path("missing.LICENCE.txt"));
  c = toy_candidate(tmp, asset_bytes);
  c.licence_path = tmp.path("empty.txt");
  refuse(c, "FORMAL_GATE_LICENCE_FILE_EMPTY:" +
                tmp.path("empty.txt"));
  c = toy_candidate(tmp, asset_bytes);
  c.asset_path = tmp.path("missing.glb");
  refuse(c, "FORMAL_GATE_ASSET_FILE_MISSING:" +
                tmp.path("missing.glb"));
  c = toy_candidate(tmp, asset_bytes);
  c.asset_path = tmp.path("empty.txt");
  c.declared_sha256_hex = formal_asset_sha256_hex("");
  refuse(c, "FORMAL_GATE_ASSET_FILE_EMPTY:" +
                tmp.path("empty.txt"));
  c = toy_candidate(tmp, asset_bytes);
  c.declared_sha256_hex =
      formal_asset_sha256_hex("different bytes");
  refuse(c, "FORMAL_GATE_SHA256_MISMATCH:toy_fixture");
  c = toy_candidate(tmp, asset_bytes);
  c.synthetic = true;
  refuse(c, "SYNTHETIC_NOT_FORMAL:toy_fixture");
}

TEST_CASE("M11 gate full pass registers exactly once",
          "[m11][advance9]") {
  TempDir tmp;
  const std::string asset_bytes = "fixture asset bytes";
  tmp.write("toy.glb", asset_bytes);
  tmp.write("toy.LICENCE.txt", "fixture licence text");
  FormalAssetGate gate(toy_requirements());
  const FormalAssetCandidate c = toy_candidate(tmp, asset_bytes);
  REQUIRE(gate.register_candidate(c).empty());
  REQUIRE(gate.present_count() == 1);
  REQUIRE(gate.is_present("toy_fixture"));
  REQUIRE(gate.registrations().size() == 1);
  REQUIRE(gate.registrations()[0].sha256_hex ==
          formal_asset_sha256_hex(asset_bytes));
  REQUIRE(gate.register_candidate(c) ==
          "FORMAL_GATE_ALREADY_PRESENT:toy_fixture");
  REQUIRE(gate.present_count() == 1);
  // The real Diamond Beach gate is untouched by all of
  // this fixture activity.
  FormalAssetGate diamond;
  REQUIRE(diamond.present_count() == 0);
  // Injected reader seam: an in-memory fake works too.
  FormalAssetGate fake(
      toy_requirements(),
      [&asset_bytes](const std::string& path,
                     std::vector<std::uint8_t>& out) {
        if (path == "mem://toy.glb")
          out.assign(asset_bytes.begin(), asset_bytes.end());
        else if (path == "mem://toy.LICENCE.txt")
          out = {'C', 'C', '0'};
        else
          return false;
        return true;
      });
  FormalAssetCandidate mc = toy_candidate(tmp, asset_bytes);
  mc.asset_path = "mem://toy.glb";
  mc.licence_path = "mem://toy.LICENCE.txt";
  REQUIRE(fake.register_candidate(mc).empty());
  REQUIRE(fake.present_count() == 1);
}

// ========================== AICL ==========================
TEST_CASE("AICL package semver and constraints",
          "[aicl][advance9]") {
  AiclSemVer v;
  REQUIRE(aicl_parse_semver("1.2.3", v).empty());
  REQUIRE(v.to_string() == "1.2.3");
  for (const char* bad :
       {"", "1.2", "1.2.3.4", "01.2.3", "v1.2.3",
        "1.2.x", "1.2.3-rc1", "-1.2.3", "1..3"})
    REQUIRE(aicl_parse_semver(bad, v) ==
            std::string("AICL_PACKAGE_VERSION_INVALID:") + bad);
  REQUIRE(v.to_string() == "1.2.3");  // untouched on refusal

  auto satisfied = [](const char* constraint,
                      const char* version) {
    AiclVersionConstraint c;
    AiclSemVer ver;
    REQUIRE(aicl_parse_constraint(constraint, c).empty());
    REQUIRE(aicl_parse_semver(version, ver).empty());
    return c.satisfied_by(ver);
  };
  REQUIRE(satisfied("^1.2.3", "1.2.3"));
  REQUIRE(satisfied("^1.2.3", "1.9.0"));
  REQUIRE_FALSE(satisfied("^1.2.3", "2.0.0"));
  REQUIRE_FALSE(satisfied("^1.2.3", "1.2.2"));
  REQUIRE(satisfied("^0.2.3", "0.2.9"));
  REQUIRE_FALSE(satisfied("^0.2.3", "0.3.0"));
  REQUIRE(satisfied("^0.0.3", "0.0.3"));
  REQUIRE_FALSE(satisfied("^0.0.3", "0.0.4"));
  REQUIRE(satisfied("~1.2.3", "1.2.9"));
  REQUIRE_FALSE(satisfied("~1.2.3", "1.3.0"));
  REQUIRE(satisfied("1.2.3", "1.2.3"));
  REQUIRE(satisfied("=1.2.3", "1.2.3"));
  REQUIRE_FALSE(satisfied("1.2.3", "1.2.4"));
  AiclVersionConstraint c;
  REQUIRE(aicl_parse_constraint("^1.2", c) ==
          "AICL_PACKAGE_CONSTRAINT_INVALID:^1.2");
  REQUIRE(aicl_parse_constraint(">=1.2.3", c) ==
          "AICL_PACKAGE_CONSTRAINT_INVALID:>=1.2.3");
  REQUIRE(aicl_parse_constraint("", c) ==
          "AICL_PACKAGE_CONSTRAINT_INVALID:");
}

TEST_CASE("AICL package manifest validation refusals",
          "[aicl][advance9]") {
  AiclPackageManifest m = pkg("core-lib", "1.0.0");
  m.scripts = {{"main.aicl", hash64('a')},
               {"util.aijs", hash64('b')}};
  REQUIRE(aicl_validate_manifest(m).empty());

  AiclPackageManifest bad = m;
  bad.name = "Core Lib";
  REQUIRE(aicl_validate_manifest(bad) ==
          "AICL_PACKAGE_NAME_INVALID:Core Lib");
  bad = m;
  bad.version = "1.0";
  REQUIRE(aicl_validate_manifest(bad) ==
          "AICL_PACKAGE_VERSION_INVALID:1.0");
  bad = m;
  bad.scripts[0].path = "main.lua";
  REQUIRE(aicl_validate_manifest(bad) ==
          "AICL_PACKAGE_SCRIPT_EXTENSION_INVALID:main.lua");
  bad = m;
  bad.scripts[0].path = "../escape.aicl";
  REQUIRE(aicl_validate_manifest(bad) ==
          "AICL_PACKAGE_SCRIPT_PATH_INVALID:../escape.aicl");
  bad = m;
  bad.scripts[0].path = "/abs.aicl";
  REQUIRE(aicl_validate_manifest(bad) ==
          "AICL_PACKAGE_SCRIPT_PATH_INVALID:/abs.aicl");
  bad = m;
  bad.scripts[0].content_hash = "xyz";
  REQUIRE(aicl_validate_manifest(bad) ==
          "AICL_PACKAGE_SCRIPT_HASH_INVALID:main.aicl");
  bad = m;
  bad.scripts.push_back({"main.aicl", hash64('c')});
  REQUIRE(aicl_validate_manifest(bad) ==
          "AICL_PACKAGE_DUPLICATE_SCRIPT_PATH:main.aicl");
  bad = m;
  bad.dependencies = {{"core-lib", "^1.0.0"}};
  REQUIRE(aicl_validate_manifest(bad) ==
          "AICL_PACKAGE_SELF_DEPENDENCY:core-lib");
  bad = m;
  bad.dependencies = {{"other", "^1.0.0"}, {"other", "~1.0.0"}};
  REQUIRE(aicl_validate_manifest(bad) ==
          "AICL_PACKAGE_DUPLICATE_DEPENDENCY:core-lib->other");
}

TEST_CASE("AICL package resolve topo order deterministic",
          "[aicl][advance9]") {
  AiclPackageManifest core = pkg("core", "1.4.0");
  core.scripts = {{"core.aicl", hash64('a')}};
  AiclPackageManifest ui = pkg("ui", "0.3.1");
  ui.scripts = {{"ui.aijs", hash64('b')}};
  ui.dependencies = {{"core", "^1.2.0"}};
  AiclPackageManifest game = pkg("game", "2.0.0");
  game.scripts = {{"game.aicl", hash64('c')}};
  game.dependencies = {{"ui", "~0.3.0"}, {"core", "^1.0.0"}};
  AiclPackageManifest audio = pkg("audio", "1.0.0");
  audio.scripts = {{"audio.aicl", hash64('d')}};

  const AiclPackageResolveResult r =
      aicl_resolve_packages({game, ui, audio, core});
  REQUIRE(r.ok());
  // Dependencies first; independent roots lexicographic.
  REQUIRE(r.load_order ==
          std::vector<std::string>{"audio", "core", "ui",
                                   "game"});
  // Same set, different input order -> same order.
  const AiclPackageResolveResult r2 =
      aicl_resolve_packages({core, audio, game, ui});
  REQUIRE(r2.ok());
  REQUIRE(r2.load_order == r.load_order);
  REQUIRE(aicl_resolve_packages({}).ok());
  REQUIRE(aicl_resolve_packages({}).load_order.empty());
}

TEST_CASE("AICL package resolve conflicts are named",
          "[aicl][advance9]") {
  AiclPackageManifest a = pkg("a", "1.0.0");
  a.scripts = {{"shared.aicl", hash64('a')}};
  AiclPackageManifest b = pkg("b", "1.0.0");
  b.scripts = {{"shared.aicl", hash64('b')}};
  REQUIRE(aicl_resolve_packages({a, b}).error ==
          "AICL_PACKAGE_DUPLICATE_SCRIPT_PATH:shared.aicl");
  REQUIRE(aicl_resolve_packages({a, a}).error ==
          "AICL_PACKAGE_DUPLICATE_PACKAGE:a");

  AiclPackageManifest needy = pkg("needy", "1.0.0");
  needy.dependencies = {{"ghost", "^1.0.0"}};
  REQUIRE(aicl_resolve_packages({needy}).error ==
          "AICL_PACKAGE_DEPENDENCY_MISSING:needy->ghost");

  AiclPackageManifest old = pkg("old", "1.0.0");
  AiclPackageManifest wants = pkg("wants", "1.0.0");
  wants.dependencies = {{"old", "^2.0.0"}};
  REQUIRE(aicl_resolve_packages({wants, old}).error ==
          "AICL_PACKAGE_VERSION_CONFLICT:wants requires old "
          "^2.0.0 have 1.0.0");

  AiclPackageManifest x = pkg("x", "1.0.0");
  x.dependencies = {{"y", "^1.0.0"}};
  AiclPackageManifest y = pkg("y", "1.0.0");
  y.dependencies = {{"z", "^1.0.0"}};
  AiclPackageManifest z = pkg("z", "1.0.0");
  z.dependencies = {{"x", "^1.0.0"}};
  REQUIRE(aicl_resolve_packages({z, y, x}).error ==
          "AICL_PACKAGE_DEPENDENCY_CYCLE:x->y->z->x");
}

TEST_CASE("AICL package manifest serialization round-trip",
          "[aicl][advance9]") {
  AiclPackageManifest m = pkg("game", "2.0.0");
  m.scripts = {{"main.aicl", hash64('a')},
               {"lib/util.aijs", hash64('b')}};
  m.dependencies = {{"core", "^1.2.0"}, {"ui", "~0.3.0"}};
  const std::string text = aicl_serialize_manifest(m);
  AiclPackageManifest back;
  REQUIRE(aicl_deserialize_manifest(text, back).empty());
  REQUIRE(back.name == m.name);
  REQUIRE(back.version == m.version);
  REQUIRE(back.scripts.size() == 2);
  REQUIRE(back.scripts[1].path == "lib/util.aijs");
  REQUIRE(back.dependencies.size() == 2);
  REQUIRE(aicl_serialize_manifest(back) == text);

  // Malformed texts: named refusal, output untouched.
  AiclPackageManifest sentinel = pkg("sentinel", "9.9.9");
  auto refuse = [&sentinel](const std::string& bad_text,
                            const std::string& expected) {
    AiclPackageManifest out = sentinel;
    REQUIRE(aicl_deserialize_manifest(bad_text, out) ==
            expected);
    REQUIRE(out.name == "sentinel");
    REQUIRE(out.version == "9.9.9");
  };
  refuse("", "AICL_PACKAGE_BAD_HEADER");
  refuse("wf-aicl-package 2\nname=x\nversion=1.0.0\nend\n",
         "AICL_PACKAGE_BAD_HEADER");
  refuse("wf-aicl-package 1\nname=x\nversion=1.0.0\n",
         "AICL_PACKAGE_MISSING_END");
  refuse("wf-aicl-package 1\nversion=1.0.0\nend\n",
         "AICL_PACKAGE_MISSING_FIELD:name");
  refuse("wf-aicl-package 1\nname=x\nend\n",
         "AICL_PACKAGE_MISSING_FIELD:version");
  refuse("wf-aicl-package 1\nname=x\nname=y\n"
         "version=1.0.0\nend\n",
         "AICL_PACKAGE_DUPLICATE_FIELD:name");
  refuse("wf-aicl-package 1\nname=x\nversion=1.0.0\n"
         "download=https://example.invalid/x\nend\n",
         "AICL_PACKAGE_UNKNOWN_FIELD:download");
  refuse("wf-aicl-package 1\nname=x\nversion=1.0\nend\n",
         "AICL_PACKAGE_VERSION_INVALID:1.0");
  refuse("wf-aicl-package 1\nname=x\nversion=1.0.0\n"
         "script=main.lua " +
             hash64('a') + "\nend\n",
         "AICL_PACKAGE_SCRIPT_EXTENSION_INVALID:main.lua");
  refuse(text + "name=extra\n",
         "AICL_PACKAGE_TRAILING_CONTENT:name=extra");
  refuse("wf-aicl-package 1\nname x\nend\n",
         "AICL_PACKAGE_BAD_LINE:name x");
}
