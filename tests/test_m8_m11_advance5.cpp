// M8/M9/M10+/M11+ advance fifth-cut tests (2026-12-25).
// CPU software layer only; real GPU NOT_VERIFIED,
// formal assets do not exist (formal_assets=0).
#include "catch_amalgamated.hpp"

#include <cmath>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance5.h"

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
DissolveTrack track_ab() {
  DissolveTrack t;
  t.from_shot = "saltflat_wide";
  t.to_shot = "beach_anchor";
  t.keys = {{2.0, 0.0f}, {2.5, 0.35f}, {3.0, 1.0f}};
  return t;
}
}  // namespace

TEST_CASE("M9 cut table forces keyframes on frame grid",
          "[m9][advance5]") {
  std::vector<CameraCut> cuts = {hard_cut(3.0, "beach"),
                                 hard_cut(7.0, "saltflat")};
  CameraCut dis;
  dis.at_s = 5.0;
  dis.shot = "diamond";
  dis.transition = CutTransition::Dissolve;
  dis.dissolve_s = 1.0;  // keyframe at dissolve end 6.0s
  cuts.push_back(dis);
  const CutKeyframeResult r = cut_keyframe_frames(cuts, 24.0, 240);
  REQUIRE(r.ok());
  REQUIRE(r.frames == std::vector<int>({72, 144, 168}));
  // Off-grid cut named-rejected, not silently snapped.
  const CutKeyframeResult bad =
      cut_keyframe_frames({hard_cut(3.02, "beach")}, 24.0, 240);
  REQUIRE(bad.error == "CUT_OFF_FRAME_GRID:beach");
  const CutKeyframeResult oor =
      cut_keyframe_frames({hard_cut(10.0, "beach")}, 24.0, 240);
  REQUIRE(oor.error == "CUT_OUT_OF_RANGE:beach");
}

TEST_CASE("M9 ffmpeg args with cuts union plan grid",
          "[m9][advance5]") {
  EncodeRequest req;
  req.frame_count = 240;
  req.fps = 24.0;
  req.gop_frames = 48;
  req.target_video_bitrate_bps = 2'000'000.0;
  req.audio_sample_rate = 0;
  const EncodePlan plan = plan_encode(req);
  REQUIRE(plan.ok());
  // 72 and 168 off the 48-grid; 96 on-grid absorbed.
  const std::vector<CameraCut> cuts = {hard_cut(3.0, "beach"),
                                       hard_cut(4.0, "mid"),
                                       hard_cut(7.0, "saltflat")};
  const FfmpegCutArgs a = ffmpeg_x264_args_with_cuts(req, plan, cuts);
  REQUIRE(a.ok());
  REQUIRE(a.inserted_cut_frames == std::vector<int>({72, 168}));
  REQUIRE(a.all_keyframe_frames ==
          std::vector<int>({0, 48, 72, 96, 144, 168, 192}));
  bool force_ok = false;
  for (std::size_t i = 0; i + 1 < a.base.args.size(); ++i)
    if (a.base.args[i] == "-force_key_frames")
      force_ok = a.base.args[i + 1].find("eq(n,72)") !=
                     std::string::npos &&
                 a.base.args[i + 1].find("eq(n,168)") !=
                     std::string::npos;
  REQUIRE(force_ok);
  // Off-grid cut propagates the named error, args cleared.
  const FfmpegCutArgs bad = ffmpeg_x264_args_with_cuts(
      req, plan, {hard_cut(3.02, "beach")});
  REQUIRE(!bad.ok());
  REQUIRE(bad.base.error == "CUT_OFF_FRAME_GRID:beach");
  REQUIRE(bad.base.args.empty());
}

TEST_CASE("M9 VBV checker window and bucket", "[m9][advance5]") {
  // Uniform 100 kbit/frame at 24fps = 2.4 Mbps mean.
  std::vector<std::int64_t> bits(240, 100'000);
  const VbvReport ok = check_vbv(bits, 24.0, 3'000'000, 4'000'000);
  REQUIRE(ok.ok);
  REQUIRE(std::abs(ok.max_window_bps - 2'400'000.0) < 1.0);
  REQUIRE(std::abs(ok.mean_bps - 2'400'000.0) < 1.0);
  // One-second burst of 200 kbit/frame breaks maxrate.
  std::vector<std::int64_t> burst = bits;
  for (int i = 96; i < 120; ++i) burst[i] = 200'000;
  const VbvReport bad = check_vbv(burst, 24.0, 3'000'000, 4'000'000);
  REQUIRE(!bad.ok);
  REQUIRE(bad.max_window_bps > 3'000'000.0);
  REQUIRE(bad.worst_window_start >= 72);
  REQUIRE(bad.worst_window_start <= 96);
  // Single huge frame overflows the bucket even when the
  // window average passes.
  std::vector<std::int64_t> spike(240, 10'000);
  spike[50] = 4'500'000;
  const VbvReport ov = check_vbv(spike, 24.0, 3'000'000, 4'000'000);
  REQUIRE(!ov.ok);
  REQUIRE(ov.bucket_overflow_frame == 50);
  // Degenerate inputs do not pass.
  REQUIRE(!check_vbv({}, 24.0, 3'000'000, 4'000'000).ok);
  REQUIRE(!check_vbv(bits, 0.0, 3'000'000, 4'000'000).ok);
}

TEST_CASE("M9 per-second strict VBV profile rewrites args",
          "[m9][advance5]") {
  EncodeRequest req;
  req.frame_count = 240;
  req.fps = 24.0;
  req.gop_frames = 48;
  req.target_video_bitrate_bps = 2'000'000.0;
  req.audio_sample_rate = 0;
  const EncodePlan plan = plan_encode(req);
  FfmpegX264Args a = ffmpeg_x264_args(req, plan);
  REQUIRE(a.ok());
  const AppliedVbv v = apply_vbv_profile(a, req, FfmpegVbvProfile{});
  REQUIRE(v.maxrate_bps == 3'000'000);
  REQUIRE(v.bufsize_bits == 800'000);  // 0.4x, not loose 2x
  bool seen_max = false, seen_buf = false;
  for (std::size_t i = 0; i + 1 < a.args.size(); ++i) {
    if (a.args[i] == "-maxrate") seen_max = a.args[i + 1] == "3000000";
    if (a.args[i] == "-bufsize") seen_buf = a.args[i + 1] == "800000";
  }
  REQUIRE(seen_max);
  REQUIRE(seen_buf);
  REQUIRE(a.shell.find("-bufsize 800000") != std::string::npos);
  REQUIRE(a.shell.find("4000000") == std::string::npos);
}

TEST_CASE("M10 dissolve editor ops undo redo rollback",
          "[m10][advance5]") {
  DissolveEditor ed;
  REQUIRE(ed.add_cut(hard_cut(0.0, "saltflat_wide")).empty());
  CameraCut dis;
  dis.at_s = 2.0;
  dis.shot = "beach_anchor";
  dis.transition = CutTransition::Dissolve;
  dis.dissolve_s = 1.0;
  REQUIRE(ed.add_cut(dis).empty());
  REQUIRE(ed.add_track(track_ab()).empty());
  const std::string after_add = ed.doc.serialize();
  REQUIRE(!after_add.empty());
  // Move a key: commits, serialization changes.
  REQUIRE(ed.move_key(0, 1, 2.6, 0.5f).empty());
  REQUIRE(ed.doc.serialize() != after_add);
  // Undo restores byte-identical state; redo reapplies.
  REQUIRE(ed.undo());
  REQUIRE(ed.doc.serialize() == after_add);
  REQUIRE(ed.redo());
  REQUIRE(ed.doc.tracks[0].keys[1].t_s == 2.6);
  // Invalid move (endpoint weight) rolls back by name,
  // document unchanged.
  const std::string before_bad = ed.doc.serialize();
  REQUIRE(ed.move_key(0, 2, 3.0, 0.9f) ==
          "DISSOLVE_ENDPOINT_WEIGHTS");
  REQUIRE(ed.doc.serialize() == before_bad);
  // Hard cut inside the dissolve window rejected by name.
  REQUIRE(ed.add_cut(hard_cut(2.5, "intruder")) ==
          "DISSOLVE_CUT_CONFLICT:intruder");
  REQUIRE(ed.doc.serialize() == before_bad);
  // Overlapping second track rejected.
  DissolveTrack overlap;
  overlap.from_shot = "beach_anchor";
  overlap.to_shot = "diamond";
  overlap.keys = {{2.8, 0.0f}, {3.6, 1.0f}};
  REQUIRE(ed.add_track(overlap).rfind("DISSOLVE_", 0) == 0);
  REQUIRE(ed.doc.tracks.size() == 1);
  // Remove + undo round-trip; empty-stack undo is false.
  REQUIRE(ed.remove_track(0).empty());
  REQUIRE(ed.doc.tracks.empty());
  REQUIRE(ed.undo());
  REQUIRE(ed.doc.tracks.size() == 1);
  DissolveEditor fresh;
  REQUIRE(!fresh.undo());
  REQUIRE(!fresh.redo());
  REQUIRE(fresh.remove_track(0) == "DISSOLVE_DOC_TRACK_INDEX");
  REQUIRE(fresh.move_key(0, 0, 0.0, 0.0f) ==
          "DISSOLVE_DOC_KEY_INDEX");
}

TEST_CASE("M10 dissolve document serialization round-trip",
          "[m10][advance5]") {
  DissolveDocument doc;
  doc.cuts = {hard_cut(0.0, "saltflat_wide")};
  CameraCut dis;
  dis.at_s = 2.0;
  dis.shot = "beach_anchor";
  dis.transition = CutTransition::Dissolve;
  dis.dissolve_s = 1.0;
  doc.cuts.push_back(dis);
  doc.tracks = {track_ab()};
  std::string err;
  const std::string text = doc.serialize(&err);
  REQUIRE(err.empty());
  DissolveDocument back;
  REQUIRE(DissolveDocument::parse(text, back, err));
  REQUIRE(back.serialize() == text);
  REQUIRE(back.cuts.size() == 2);
  REQUIRE(back.tracks[0].keys.size() == 3);
  REQUIRE(std::abs(back.tracks[0].keys[1].weight_b - 0.35f) < 1e-6f);
  // Malformed inputs named-rejected.
  DissolveDocument junk;
  REQUIRE(!DissolveDocument::parse("hello\n", junk, err));
  REQUIRE(err == "DISSOLVE_DOC_BAD_HEADER");
  REQUIRE(!DissolveDocument::parse(
      "wf-dissolve-doc 1\ncut x hard 0 a\n", junk, err));
  REQUIRE(err == "DISSOLVE_DOC_BAD_NUMBER");
  REQUIRE(!DissolveDocument::parse(
      "wf-dissolve-doc 1\ntrack a b 2 0 0\n", junk, err));
  REQUIRE(err == "DISSOLVE_DOC_BAD_TRACK");
  // Whitespace shot name cannot serialize.
  DissolveDocument bad = doc;
  bad.cuts[0].shot = "two words";
  REQUIRE(bad.serialize(&err).empty());
  REQUIRE(err == "DISSOLVE_DOC_BAD_SHOT_NAME");
}

TEST_CASE("M11 sculpted ice mesh deterministic facets",
          "[m11][advance5]") {
  IceSculptParams p;
  p.subdivisions = 3;
  std::vector<render::SoftTriangle> tris;
  const IceSculptStats st =
      build_sculpted_ice(Vec3{0, 0, 0}, p, 1, tris);
  REQUIRE(st.triangles == 20u * 64u);
  REQUIRE(tris.size() == st.triangles);
  REQUIRE(st.vertices > 600);
  REQUIRE(st.facet_triangles > 0);  // plane cuts bite
  REQUIRE(st.volume_m3 > 0.05);
  REQUIRE(st.volume_m3 < 1.5);
  // Ground contact and sane bbox.
  REQUIRE(std::abs(st.bbox_min.y) < 1e-5f);
  REQUIRE(st.bbox_max.y > 0.3f);
  REQUIRE(st.bbox_max.y < 1.2f);
  // Deterministic: same params, identical first vertex
  // and volume; different seed differs.
  std::vector<render::SoftTriangle> tris2;
  const IceSculptStats st2 =
      build_sculpted_ice(Vec3{0, 0, 0}, p, 1, tris2);
  REQUIRE(st2.volume_m3 == st.volume_m3);
  REQUIRE(tris2[0].v[0].x == tris[0].v[0].x);
  IceSculptParams p2 = p;
  p2.seed = 99;
  std::vector<render::SoftTriangle> tris3;
  const IceSculptStats st3 =
      build_sculpted_ice(Vec3{0, 0, 0}, p2, 1, tris3);
  REQUIRE(st3.volume_m3 != st.volume_m3);
  // No cut planes -> no facets, larger volume.
  IceSculptParams p3 = p;
  p3.cut_planes = 0;
  std::vector<render::SoftTriangle> tris4;
  const IceSculptStats st4 =
      build_sculpted_ice(Vec3{0, 0, 0}, p3, 1, tris4);
  REQUIRE(st4.facet_triangles == 0);
  REQUIRE(st4.volume_m3 > st.volume_m3);
  // Flat normals are unit length.
  for (const auto& tri : tris)
    REQUIRE(std::abs(tri.n[0].length() - 1.0f) < 1e-4f);
  // Invalid params build nothing.
  IceSculptParams bad = p;
  bad.subdivisions = 9;
  std::vector<render::SoftTriangle> none;
  REQUIRE(build_sculpted_ice(Vec3{}, bad, 1, none).triangles == 0);
  REQUIRE(none.empty());
}

TEST_CASE("M11 grass wind phase closes over 16s loop",
          "[m11][advance5]") {
  GrassWindParams p;
  const Vec3 tuft{3.2f, 0.0f, -1.7f};
  for (double t : {0.0, 1.3, 3.7, 7.9, 12.25, 15.9}) {
    const Vec3 a = grass_wind_offset(tuft, 1.0f, t, p);
    const Vec3 b = grass_wind_offset(tuft, 1.0f, t + 16.0, p);
    REQUIRE((a - b).length() < 1e-6f);
    const Vec3 c = grass_wind_offset(tuft, 1.0f, t + 32.0, p);
    REQUIRE((a - c).length() < 1e-6f);
  }
  // Base pinned, tip moves, amplitude bounded.
  REQUIRE(grass_wind_offset(tuft, 0.0f, 2.0, p).length() == 0.0f);
  float max_tip = 0.0f;
  for (int i = 0; i < 160; ++i) {
    const Vec3 o = grass_wind_offset(tuft, 1.0f, i * 0.1, p);
    max_tip = std::max(max_tip, o.length());
    REQUIRE(o.length() <= p.amplitude_m + 1e-6f);
    // Half height sways a quarter of the tip (h^2).
    const Vec3 half = grass_wind_offset(tuft, 0.5f, i * 0.1, p);
    REQUIRE(std::abs(half.length() * 4.0f - o.length()) < 1e-6f);
  }
  REQUIRE(max_tip > 0.5f * p.amplitude_m);  // sway actually moves
  // Spatial phase: neighbouring tufts differ.
  const Vec3 a = grass_wind_offset(Vec3{0, 0, 0}, 1.0f, 2.0, p);
  const Vec3 b = grass_wind_offset(Vec3{2.0f, 0, 0}, 1.0f, 2.0, p);
  REQUIRE((a - b).length() > 1e-4f);
  // apply_grass_wind displaces card tips, base stays.
  GrassBladeParams gp;
  gp.seed = 5;
  std::vector<render::SoftTriangle> tris;
  build_grass_blade_cards(tuft, 20.0f, gp, 2, tris);
  REQUIRE(!tris.empty());
  std::vector<render::SoftTriangle> moved = tris;
  apply_grass_wind(moved, 0, moved.size(), tuft, 0.0f,
                   gp.height_m, 2.0, p);
  float max_disp = 0.0f;
  for (std::size_t i = 0; i < tris.size(); ++i)
    for (int k = 0; k < 3; ++k) {
      const float d = (moved[i].v[k] - tris[i].v[k]).length();
      max_disp = std::max(max_disp, d);
      if (tris[i].v[k].y < 1e-6f) REQUIRE(d == 0.0f);
    }
  REQUIRE(max_disp > 0.005f);
  // Loop closure on geometry: t and t+16 identical.
  std::vector<render::SoftTriangle> looped = tris;
  apply_grass_wind(looped, 0, looped.size(), tuft, 0.0f,
                   gp.height_m, 18.0, p);
  for (std::size_t i = 0; i < tris.size(); ++i)
    for (int k = 0; k < 3; ++k)
      REQUIRE((moved[i].v[k] - looped[i].v[k]).length() < 1e-6f);
}
