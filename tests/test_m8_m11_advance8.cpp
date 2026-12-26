// M10+/M11+ advance eighth-cut tests (2026-12-25).
// CPU software layer only; real GPU NOT_VERIFIED,
// formal assets do not exist (formal_assets=0).
#include "catch_amalgamated.hpp"

#include <cmath>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance8.h"

using namespace wf;
using namespace wf::milestone;

namespace {
CameraCut hard_cut(double at, const char* shot) {
  CameraCut c;
  c.at_s = at;
  c.shot = shot;
  c.transition = CutTransition::Hard;
  return c;
}
DissolveDocument doc_ab() {
  DissolveDocument doc;
  doc.cuts = {hard_cut(0.0, "saltflat_wide")};
  CameraCut dis;
  dis.at_s = 2.0;
  dis.shot = "beach_anchor";
  dis.transition = CutTransition::Dissolve;
  dis.dissolve_s = 1.0;
  doc.cuts.push_back(dis);
  doc.cuts.push_back(hard_cut(5.0, "diamond"));
  DissolveTrack t;
  t.from_shot = "saltflat_wide";
  t.to_shot = "beach_anchor";
  t.keys = {{2.0, 0.0f}, {2.5, 0.35f}, {3.0, 1.0f}};
  doc.tracks = {t};
  return doc;
}
std::vector<ShotFrameStream> streams_64x36(int frames) {
  std::vector<ShotFrameStream> out;
  for (const char* shot :
       {"saltflat_wide", "beach_anchor", "diamond"}) {
    ShotFrameStream s;
    s.shot = shot;
    for (int f = 0; f < frames; ++f)
      s.frames.push_back(synthetic_shot_frame(shot, 64, 36, f));
    out.push_back(std::move(s));
  }
  return out;
}
SequencerClock make_clock(ClockEndPolicy end =
                              ClockEndPolicy::Clamp) {
  return SequencerClock(doc_ab(), 24.0, 168, "saltflat_wide",
                        streams_64x36(168), end);
}
}  // namespace

TEST_CASE("M10 clock play pause seek rate drive dissolve blend",
          "[m10][advance8]") {
  SequencerClock clock = make_clock();
  REQUIRE(clock.ok());
  REQUIRE(!clock.playing());
  REQUIRE(clock.current_frame() == 0);

  // Paused advance is a bit-identical freeze.
  REQUIRE(clock.advance(1.0) == 0);
  REQUIRE(clock.position_frames() == 0.0);

  // Play 2.5 s at 24 fps -> frame 60, mid-dissolve
  // (dissolve 2.0-3.0 s, key weight 0.35 at 2.5 s).
  REQUIRE(clock.play().empty());
  REQUIRE(clock.advance(2.5) == 60);
  ClockSample s = clock.sample();
  REQUIRE(s.ok());
  REQUIRE(s.frame == 60);
  REQUIRE(s.dissolving);
  REQUIRE(s.shot_a == "saltflat_wide");
  REQUIRE(s.shot_b == "beach_anchor");
  REQUIRE(std::abs(s.weight_b - 0.35f) < 1e-6f);
  // Blended pixels equal the advance7 blend at that weight.
  auto streams = streams_64x36(168);
  BlendResult expect = blend_frames_linear(
      streams[0].frames[60], streams[1].frames[60], 0.35f);
  REQUIRE(expect.ok());
  REQUIRE(s.pixels.rgb == expect.frame.rgb);
  REQUIRE(s.pixel_hash == rgb_frame_hash(expect.frame));

  // Pause freezes mid-dissolve; sample is stable.
  REQUIRE(clock.pause().empty());
  const double frozen = clock.position_frames();
  REQUIRE(clock.advance(10.0) == 60);
  REQUIRE(clock.position_frames() == frozen);
  REQUIRE(clock.sample().pixel_hash == s.pixel_hash);

  // Seek lands exactly: 5.0 s hard cut to diamond.
  REQUIRE(clock.seek_seconds(5.0).empty());
  s = clock.sample();
  REQUIRE(s.frame == 120);
  REQUIRE(!s.dissolving);
  REQUIRE(s.shot_a == "diamond");
  REQUIRE(s.pixels.rgb == streams[2].frames[120].rgb);

  // Seek refusals are named, position untouched.
  REQUIRE(clock.seek_frames(-1.0) ==
          "CLOCK_SEEK_OUT_OF_RANGE");
  REQUIRE(clock.seek_frames(168.0) ==
          "CLOCK_SEEK_OUT_OF_RANGE");
  REQUIRE(clock.seek_frames(std::nan("")) ==
          "CLOCK_SEEK_NON_FINITE");
  REQUIRE(clock.current_frame() == 120);

  // Rate: half speed advances half the frames, double
  // speed double; zero/absurd rates named-refused.
  REQUIRE(clock.seek_frames(0.0).empty());
  REQUIRE(clock.set_rate(0.5).empty());
  REQUIRE(clock.play().empty());
  REQUIRE(clock.advance(2.0) == 24);   // 2s * 0.5 * 24fps
  REQUIRE(clock.set_rate(2.0).empty());
  REQUIRE(clock.advance(1.0) == 72);   // +1s * 2 * 24fps
  REQUIRE(clock.set_rate(0.0) == "CLOCK_RATE_INVALID");
  REQUIRE(clock.set_rate(100.0) == "CLOCK_RATE_INVALID");
  REQUIRE(clock.rate() == 2.0);

  // Reverse playback walks back and stops at the start.
  REQUIRE(clock.set_rate(-1.0).empty());
  REQUIRE(clock.advance(1.0) == 48);
  REQUIRE(clock.advance(10.0) == 0);
  REQUIRE(!clock.playing());

  // Clamped end stops transport; play restarts from top.
  REQUIRE(clock.set_rate(1.0).empty());
  REQUIRE(clock.seek_frames(160.0).empty());
  REQUIRE(clock.play().empty());
  REQUIRE(clock.advance(10.0) == 167);
  REQUIRE(!clock.playing());
  REQUIRE(clock.ended());
  REQUIRE(clock.play().empty());
  REQUIRE(clock.current_frame() == 0);
  REQUIRE(clock.playing());
}

TEST_CASE("M10 clock loop policy wraps seek and advance",
          "[m10][advance8]") {
  SequencerClock clock = make_clock(ClockEndPolicy::Loop);
  REQUIRE(clock.ok());
  REQUIRE(clock.seek_frames(200.0).empty());  // 200-168=32
  REQUIRE(clock.current_frame() == 32);
  REQUIRE(clock.seek_frames(-8.0).empty());   // wraps to 160
  REQUIRE(clock.current_frame() == 160);
  REQUIRE(clock.play().empty());
  REQUIRE(clock.advance(1.0) == 16);  // 160+24=184-168
  REQUIRE(clock.playing());           // loop never ends
  REQUIRE(!clock.ended());
}

TEST_CASE("M10 clock op replay deterministic and sensitive",
          "[m10][advance8]") {
  using K = ClockOp::Kind;
  const std::vector<ClockOp> ops = {
      {K::Play, 0.0},     {K::Advance, 1.0},
      {K::Pause, 0.0},    {K::Advance, 5.0},   // frozen
      {K::SeekFrame, 60}, {K::Play, 0.0},
      {K::SetRate, 0.5},  {K::Advance, 1.0},   // +12 -> 72
      {K::SetRate, 2.0},  {K::Advance, 0.5},   // +24 -> 96
      {K::SeekFrame, 120},
  };
  ClockReplayResult a = replay_clock_ops(make_clock(), ops);
  ClockReplayResult b = replay_clock_ops(make_clock(), ops);
  REQUIRE(a.ok());
  REQUIRE(a.hash == b.hash);
  REQUIRE(a.frames == b.frames);
  REQUIRE(a.frames ==
          std::vector<int>{0, 24, 24, 24, 60, 60, 60, 72, 72, 96,
                           120});
  // A different seek changes the replay hash.
  std::vector<ClockOp> ops2 = ops;
  ops2[4].value = 61;
  ClockReplayResult c = replay_clock_ops(make_clock(), ops2);
  REQUIRE(c.ok());
  REQUIRE(c.hash != a.hash);
  // Bad op surfaces by name.
  std::vector<ClockOp> ops3 = ops;
  ops3.push_back({K::SeekFrame, 9999});
  REQUIRE(replay_clock_ops(make_clock(), ops3).error ==
          "CLOCK_SEEK_OUT_OF_RANGE");
  // Invalid construction named.
  SequencerClock bad(doc_ab(), 0.0, 168, "saltflat_wide",
                     streams_64x36(4));
  REQUIRE(!bad.ok());
  REQUIRE(bad.error() == "CLOCK_FPS_INVALID");
}

TEST_CASE("M11 ice editor fields set undo redo named refusals",
          "[m11][advance8]") {
  IceMaterialEditor ed;
  REQUIRE(ed.params().thickness_m == 0.85f);
  REQUIRE(!ed.can_undo());
  REQUIRE(ed.undo() == "ICE_EDITOR_NOTHING_TO_UNDO");
  REQUIRE(ed.redo() == "ICE_EDITOR_NOTHING_TO_REDO");

  REQUIRE(ed.set("thickness_m", 1.20f).empty());
  REQUIRE(ed.set("sigma_r", 3.10f).empty());
  REQUIRE(ed.params().thickness_m == 1.20f);
  REQUIRE(ed.undo_depth() == 2);

  // Named refusals leave params and stacks untouched.
  REQUIRE(ed.set("nope", 1.0f) ==
          "ICE_EDITOR_UNKNOWN_FIELD:nope");
  REQUIRE(ed.set("thickness_m", 99.0f) ==
          "ICE_EDITOR_VALUE_OUT_OF_RANGE:thickness_m");
  REQUIRE(ed.set("roughness",
                 static_cast<float>(std::nan(""))) ==
          "ICE_EDITOR_VALUE_NON_FINITE:roughness");
  REQUIRE(ed.params().thickness_m == 1.20f);
  REQUIRE(ed.undo_depth() == 2);

  // No-op set adds no undo entry.
  REQUIRE(ed.set("thickness_m", 1.20f).empty());
  REQUIRE(ed.undo_depth() == 2);

  REQUIRE(ed.undo().empty());
  REQUIRE(ed.params().sigma_per_m.x == 2.6f);
  REQUIRE(ed.params().thickness_m == 1.20f);
  REQUIRE(ed.undo().empty());
  REQUIRE(ed.params().thickness_m == 0.85f);
  REQUIRE(ed.redo().empty());
  REQUIRE(ed.params().thickness_m == 1.20f);
  // A fresh edit clears the redo stack.
  REQUIRE(ed.set("wrap", 0.60f).empty());
  REQUIRE(!ed.can_redo());
  REQUIRE(ed.redo() == "ICE_EDITOR_NOTHING_TO_REDO");

  // Every declared field is gettable/settable in range.
  for (const IceParamField& f : ice_param_fields()) {
    float v = -1.0f;
    REQUIRE(ice_param_get(ed.params(), f.name, v));
    REQUIRE(v >= f.lo);
    REQUIRE(v <= f.hi);
    REQUIRE(f.step > 0.0f);
  }
}

TEST_CASE("M11 ice editor binding tracks edits, serialize roundtrip",
          "[m11][advance8]") {
  IceMaterialEditor ed;
  REQUIRE(ed.set("thickness_m", 1.50f).empty());
  REQUIRE(ed.set("sigma_g", 0.80f).empty());
  IceMaterialBinding binding = ed.binding();
  REQUIRE(binding.ok());
  REQUIRE(binding.params.thickness_m == 1.50f);
  const Vec3 absorb = ed.params().absorption();
  REQUIRE(std::abs(absorb.y -
                   std::exp(-0.80f * 1.50f)) < 1e-6f);

  const std::string text = ed.serialize();
  IceMaterialEditor ed2;
  REQUIRE(ed2.deserialize(text).empty());
  REQUIRE(ed2.params().thickness_m == 1.50f);
  REQUIRE(ed2.params().sigma_per_m.y == 0.80f);
  REQUIRE(ed2.serialize() == text);
  // Load is one undo step back to defaults.
  REQUIRE(ed2.undo().empty());
  REQUIRE(ed2.params().thickness_m == 0.85f);

  // Malformed loads refused by name, state untouched.
  IceMaterialEditor ed3;
  REQUIRE(ed3.deserialize("garbage\n") ==
          "ICE_EDITOR_BAD_HEADER");
  REQUIRE(ed3.deserialize(
              "wf-ice-material 1\nthickness_m=99\n") ==
          "ICE_EDITOR_VALUE_OUT_OF_RANGE:thickness_m");
  REQUIRE(ed3.deserialize(
              "wf-ice-material 1\nbogus=1\n") ==
          "ICE_EDITOR_UNKNOWN_FIELD:bogus");
  REQUIRE(ed3.deserialize(
              "wf-ice-material 1\nthickness_m=abc\n") ==
          "ICE_EDITOR_BAD_VALUE:thickness_m");
  REQUIRE(ed3.params().thickness_m == 0.85f);
  REQUIRE(!ed3.can_undo());
}

TEST_CASE("M11 diamond beach formal requirements honest list",
          "[m11][advance8]") {
  const auto reqs = diamond_beach_formal_requirements();
  REQUIRE(validate_formal_requirements(reqs).empty());
  REQUIRE(reqs.size() == 10);
  // Nothing present: the list must not pretend otherwise.
  REQUIRE(formal_assets_present(reqs) == 0);
  int required = 0;
  for (const FormalAssetRequirement& r : reqs) {
    REQUIRE(r.status == "REQUIRED_NOT_PRESENT");
    REQUIRE(!std::string(asset_licence_route_name(r.route))
                 .empty());
    if (r.required) ++required;
    if (r.format == "glb") {
      REQUIRE(r.max_triangles > 0);
      REQUIRE(r.lod_levels >= 2);
    }
  }
  REQUIRE(required == 6);
  // Hero ice + black sand + sky are the anchor-critical set.
  auto has = [&](const char* id) {
    for (const auto& r : reqs)
      if (r.id == id) return r.required;
    return false;
  };
  REQUIRE(has("ice_chunk_hero"));
  REQUIRE(has("black_sand_albedo"));
  REQUIRE(has("sky_hdri_sunset"));

  // Structural violations named.
  auto dup = reqs;
  dup.push_back(reqs[0]);
  REQUIRE(validate_formal_requirements(dup) ==
          "FORMAL_REQ_DUPLICATE_ID:ice_chunk_hero");
  auto bad = reqs;
  bad[0].max_triangles = 0;
  REQUIRE(validate_formal_requirements(bad) ==
          "FORMAL_REQ_GEOMETRY_BUDGET_MISSING:ice_chunk_hero");
  auto fake = reqs;
  fake[0].status = "DONE_TRUST_ME";
  REQUIRE(validate_formal_requirements(fake) ==
          "FORMAL_REQ_STATUS_UNKNOWN:ice_chunk_hero");
  REQUIRE(validate_formal_requirements({}) == "FORMAL_REQ_EMPTY");
}
