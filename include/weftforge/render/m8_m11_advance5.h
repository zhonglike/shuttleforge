// Shuttleforge M8/M9/M10+/M11+ advance, fifth cut
// (2026-12-25 late, based on 88e0227).
//
//  M8: preset-parameter 1080 preview re-render v3 lives
//      in docs/reports/tri-backend-20261225/v3 (Vulkan +
//      OpenGL llvmpipe, old v2 images kept, labelled old
//      parameters). No 4K this cut (memory tight; 4K only
//      after the 1080 passes owner judgement).
//  M9: long-form VBV window checker (per-second sliding
//      window + token bucket model over measured packet
//      bits) and Sequencer cut -> forced keyframe linkage
//      on top of the fourth-cut plan-driven ffmpeg args.
//      Real 240-frame encode verification in
//      tools/m9_vbv_long.sh (ffprobe packet accounting).
//  M10+: dissolve track editor data layer: document with
//      add/remove/move-key operations, whole-document
//      validation reusing fourth-cut conflict rules,
//      rollback on named error, undo/redo snapshot stacks,
//      deterministic text serialization round-trip.
//  M11+: sculpted ice mesh pilot (icosphere + value-noise
//      displacement + plane-cut facets, flat normals,
//      Diamond Beach close-up vs old box in the demo) and
//      grass-card wind sway (vertex wind phase, integer
//      cycles over the 16 s loop so phase closes exactly).
//      formal_assets stays 0.
//
// CPU software layer only. Real GPU NOT_VERIFIED;
// carrier 0/4, template 0/7, READY NONE, M7 gate
// untouched (canonical excepted; memory gate closed).
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance4.h"

namespace wf::milestone {

// ============================ M9 ============================
// Sequencer cut table -> forced keyframe frames. A hard
// cut must land on an I-frame (the new shot cannot depend
// on the old shot's GOP); a dissolve cut forces a
// keyframe at the dissolve end (first fully-new-shot
// frame). Cuts off the frame grid are named-rejected:
// the Sequencer owns frame alignment, the encoder must
// not silently snap a cut to a neighbouring frame.
struct CutKeyframeResult {
  std::string error;             // named, empty = ok
  std::vector<int> frames;       // sorted, unique, in range
  bool ok() const { return error.empty(); }
};

inline CutKeyframeResult cut_keyframe_frames(
    const std::vector<CameraCut>& cuts, double fps,
    int frame_count) {
  CutKeyframeResult out;
  if (!(fps > 0.0) || frame_count <= 0) {
    out.error = "CUT_KEYFRAME_GRID_INVALID";
    return out;
  }
  for (const CameraCut& c : cuts) {
    const double t = c.transition == CutTransition::Dissolve
                         ? c.at_s + c.dissolve_s
                         : c.at_s;
    const double exact = t * fps;
    const long frame = std::lround(exact);
    if (std::abs(exact - static_cast<double>(frame)) > 1e-4) {
      out.error = "CUT_OFF_FRAME_GRID:" + c.shot;
      return out;
    }
    if (frame < 0 || frame >= frame_count) {
      out.error = "CUT_OUT_OF_RANGE:" + c.shot;
      return out;
    }
    out.frames.push_back(static_cast<int>(frame));
  }
  std::sort(out.frames.begin(), out.frames.end());
  out.frames.erase(std::unique(out.frames.begin(), out.frames.end()),
                   out.frames.end());
  return out;
}

// Fourth-cut plan-driven args plus cut-forced keyframes.
// Cut frames already on the plan I-grid are absorbed;
// cut frames off-grid are inserted into the force
// expression (x264 starts a new GOP there; the remaining
// plan grid frames stay forced) and reported in
// inserted_cut_frames so resume accounting sees them.
struct FfmpegCutArgs {
  FfmpegX264Args base;
  std::vector<int> cut_frames;
  std::vector<int> inserted_cut_frames;  // not on plan grid
  std::vector<int> all_keyframe_frames;  // plan I union cuts
  bool ok() const { return base.ok(); }
};

inline FfmpegCutArgs ffmpeg_x264_args_with_cuts(
    const EncodeRequest& req, const EncodePlan& plan,
    const std::vector<CameraCut>& cuts) {
  FfmpegCutArgs out;
  out.base = ffmpeg_x264_args(req, plan);
  if (!out.base.ok()) return out;
  CutKeyframeResult ck =
      cut_keyframe_frames(cuts, req.fps, req.frame_count);
  if (!ck.ok()) {
    out.base.error = ck.error;
    out.base.args.clear();
    out.base.shell.clear();
    return out;
  }
  out.cut_frames = ck.frames;
  out.all_keyframe_frames = out.base.keyframe_frames;
  for (int f : ck.frames) {
    if (std::find(out.base.keyframe_frames.begin(),
                  out.base.keyframe_frames.end(),
                  f) == out.base.keyframe_frames.end()) {
      out.inserted_cut_frames.push_back(f);
      out.all_keyframe_frames.push_back(f);
    }
  }
  std::sort(out.all_keyframe_frames.begin(),
            out.all_keyframe_frames.end());
  if (out.inserted_cut_frames.empty()) return out;
  // Rebuild the force_key_frames expression over the union.
  std::string force;
  for (std::size_t i = 0; i < out.all_keyframe_frames.size(); ++i) {
    if (i) force += "+";
    force += "eq(n," + std::to_string(out.all_keyframe_frames[i]) + ")";
  }
  for (std::size_t i = 0; i + 1 < out.base.args.size(); ++i) {
    if (out.base.args[i] == "-force_key_frames")
      out.base.args[i + 1] = "expr:" + force;
  }
  out.base.shell.clear();
  for (std::size_t i = 0; i < out.base.args.size(); ++i) {
    if (i) out.base.shell += " ";
    if (out.base.args[i].rfind("expr:", 0) == 0)
      out.base.shell += "'" + out.base.args[i] + "'";
    else
      out.base.shell += out.base.args[i];
  }
  return out;
}

// Long-form per-second-strict VBV profile. Measured
// finding (5th cut, 240-frame spike encode): the
// fourth-cut derivation bufsize = 2x bitrate constrains
// the decoder bucket but NOT the sliding one-second
// rate -- saved bits burst to 5.78 Mbps against a
// 3 Mbps maxrate. A bufsize of 0.4x bitrate (0.27 s of
// maxrate) brings the worst one-second window under
// maxrate on the same content. The loose derivation
// stays for short clips; delivery encodes that promise
// a per-second cap must apply this profile explicitly.
struct FfmpegVbvProfile {
  double maxrate_factor = 1.5;        // x target bitrate
  double bufsize_bitrate_factor = 0.4;  // x target bitrate
};
struct AppliedVbv {
  std::int64_t maxrate_bps = 0;
  std::int64_t bufsize_bits = 0;
};

// Rewrite -maxrate/-bufsize in generated args (and the
// shell log form) to the profile values.
inline AppliedVbv apply_vbv_profile(FfmpegX264Args& a,
                                    const EncodeRequest& req,
                                    const FfmpegVbvProfile& p) {
  AppliedVbv out;
  out.maxrate_bps = static_cast<std::int64_t>(std::llround(
      req.target_video_bitrate_bps * p.maxrate_factor));
  out.bufsize_bits = static_cast<std::int64_t>(std::llround(
      req.target_video_bitrate_bps * p.bufsize_bitrate_factor));
  for (std::size_t i = 0; i + 1 < a.args.size(); ++i) {
    if (a.args[i] == "-maxrate")
      a.args[i + 1] = std::to_string(out.maxrate_bps);
    if (a.args[i] == "-bufsize")
      a.args[i + 1] = std::to_string(out.bufsize_bits);
  }
  a.shell.clear();
  for (std::size_t i = 0; i < a.args.size(); ++i) {
    if (i) a.shell += " ";
    if (a.args[i].rfind("expr:", 0) == 0)
      a.shell += "'" + a.args[i] + "'";
    else
      a.shell += a.args[i];
  }
  return out;
}

// VBV verification over measured per-frame packet bits
// (ffprobe pkt_size * 8, presentation order). Two checks:
//  1. sliding one-second window (round(fps) frames) bit
//     sum must not exceed maxrate -- the per-second rate
//     the delivery spec promises;
//  2. token bucket: capacity bufsize, drain maxrate/fps
//     per frame, frame bits added on arrival; overflow
//     means a decoder buffer of bufsize would overrun.
// This is a verification model over measured packets, not
// a claim about x264 internals.
struct VbvReport {
  bool ok = false;
  double max_window_bps = 0.0;   // worst 1 s window sum
  int worst_window_start = -1;   // frame index
  double max_bucket_bits = 0.0;  // peak bucket occupancy
  int bucket_overflow_frame = -1;
  std::int64_t total_bits = 0;
  double mean_bps = 0.0;
};

inline VbvReport check_vbv(const std::vector<std::int64_t>& frame_bits,
                           double fps, std::int64_t maxrate_bps,
                           std::int64_t bufsize_bits) {
  VbvReport r;
  if (frame_bits.empty() || !(fps > 0.0) || maxrate_bps <= 0 ||
      bufsize_bits <= 0)
    return r;
  const int win = std::max(1, static_cast<int>(std::lround(fps)));
  std::int64_t window_sum = 0;
  double bucket = 0.0;
  const double drain = static_cast<double>(maxrate_bps) / fps;
  bool window_ok = true;
  for (std::size_t i = 0; i < frame_bits.size(); ++i) {
    r.total_bits += frame_bits[i];
    window_sum += frame_bits[i];
    if (static_cast<int>(i) >= win)
      window_sum -= frame_bits[i - win];
    if (static_cast<int>(i) + 1 >= win ||
        i + 1 == frame_bits.size()) {
      // Partial first window scales to a full second only
      // when the whole stream is shorter than one second.
      double w = static_cast<double>(window_sum);
      if (static_cast<int>(frame_bits.size()) < win)
        w = w * fps / static_cast<double>(frame_bits.size());
      if (w > r.max_window_bps) {
        r.max_window_bps = w;
        r.worst_window_start =
            static_cast<int>(i) + 1 - std::min(win,
                static_cast<int>(i) + 1);
      }
      if (w > static_cast<double>(maxrate_bps)) window_ok = false;
    }
    bucket = std::max(0.0, bucket - drain) +
             static_cast<double>(frame_bits[i]);
    r.max_bucket_bits = std::max(r.max_bucket_bits, bucket);
    if (bucket > static_cast<double>(bufsize_bits) &&
        r.bucket_overflow_frame < 0)
      r.bucket_overflow_frame = static_cast<int>(i);
  }
  r.mean_bps = static_cast<double>(r.total_bits) * fps /
               static_cast<double>(frame_bits.size());
  r.ok = window_ok && r.bucket_overflow_frame < 0;
  return r;
}

// ============================ M10+ ==========================
// Dissolve-track editor data layer. The document owns the
// camera-cut table plus dissolve tracks; every mutating
// operation validates the whole document (fourth-cut
// per-track rules + pairwise track-window overlap) and
// either commits with an undo snapshot or rolls back with
// a named error, document byte-identical. Undo/redo are
// snapshot stacks of the deterministic serialization, so
// undo correctness is serialization equality, testable.
struct DissolveDocument {
  std::vector<CameraCut> cuts;
  std::vector<DissolveTrack> tracks;

  std::string validate() const {
    for (const DissolveTrack& t : tracks) {
      std::string e = validate_dissolve_track(t, cuts);
      if (!e.empty()) return e;
    }
    for (std::size_t i = 0; i < tracks.size(); ++i)
      for (std::size_t j = i + 1; j < tracks.size(); ++j) {
        const DissolveTrack& a = tracks[i];
        const DissolveTrack& b = tracks[j];
        if (a.window_start() < b.window_end() &&
            b.window_start() < a.window_end())
          return "DISSOLVE_TRACK_OVERLAP:" + a.to_shot + "/" +
                 b.to_shot;
      }
    return "";
  }

  // Deterministic text form (editor file contract v1):
  //   wf-dissolve-doc 1
  //   cut <at_s> <hard|dissolve> <dissolve_s> <shot>
  //   track <from> <to> <nkeys> <t> <w> [<t> <w> ...]
  // Shot names must not contain whitespace (named error
  // on serialize, parse rejects malformed lines by name).
  std::string serialize(std::string* error = nullptr) const {
    auto bad_name = [](const std::string& s) {
      return s.empty() ||
             s.find_first_of(" \t\r\n") != std::string::npos;
    };
    std::string out = "wf-dissolve-doc 1\n";
    char buf[512];
    for (const CameraCut& c : cuts) {
      if (bad_name(c.shot)) {
        if (error) *error = "DISSOLVE_DOC_BAD_SHOT_NAME";
        return "";
      }
      std::snprintf(buf, sizeof(buf), "cut %.9g %s %.9g %s\n",
                    c.at_s,
                    c.transition == CutTransition::Dissolve
                        ? "dissolve"
                        : "hard",
                    c.dissolve_s, c.shot.c_str());
      out += buf;
    }
    for (const DissolveTrack& t : tracks) {
      if (bad_name(t.from_shot) || bad_name(t.to_shot)) {
        if (error) *error = "DISSOLVE_DOC_BAD_SHOT_NAME";
        return "";
      }
      std::snprintf(buf, sizeof(buf), "track %s %s %zu",
                    t.from_shot.c_str(), t.to_shot.c_str(),
                    t.keys.size());
      out += buf;
      for (const DissolveKeyframe& k : t.keys) {
        std::snprintf(buf, sizeof(buf), " %.9g %.9g", k.t_s,
                      static_cast<double>(k.weight_b));
        out += buf;
      }
      out += "\n";
    }
    if (error) error->clear();
    return out;
  }

  static bool parse(const std::string& text, DissolveDocument& doc,
                    std::string& error) {
    doc = DissolveDocument{};
    std::size_t pos = 0;
    bool header = false;
    while (pos < text.size()) {
      std::size_t eol = text.find('\n', pos);
      if (eol == std::string::npos) eol = text.size();
      std::string line = text.substr(pos, eol - pos);
      pos = eol + 1;
      if (line.empty()) continue;
      // Tokenize on spaces.
      std::vector<std::string> tok;
      std::size_t p = 0;
      while (p < line.size()) {
        std::size_t sp = line.find(' ', p);
        if (sp == std::string::npos) sp = line.size();
        if (sp > p) tok.push_back(line.substr(p, sp - p));
        p = sp + 1;
      }
      if (tok.empty()) continue;
      if (!header) {
        if (tok.size() == 2 && tok[0] == "wf-dissolve-doc" &&
            tok[1] == "1") {
          header = true;
          continue;
        }
        error = "DISSOLVE_DOC_BAD_HEADER";
        return false;
      }
      auto num = [](const std::string& s, double& v) {
        char* end = nullptr;
        v = std::strtod(s.c_str(), &end);
        return end != s.c_str() && *end == '\0';
      };
      if (tok[0] == "cut" && tok.size() == 5) {
        CameraCut c;
        double dis = 0.0;
        if (!num(tok[1], c.at_s) || !num(tok[3], dis)) {
          error = "DISSOLVE_DOC_BAD_NUMBER";
          return false;
        }
        if (tok[2] == "hard")
          c.transition = CutTransition::Hard;
        else if (tok[2] == "dissolve")
          c.transition = CutTransition::Dissolve;
        else {
          error = "DISSOLVE_DOC_BAD_TRANSITION";
          return false;
        }
        c.dissolve_s = dis;
        c.shot = tok[4];
        doc.cuts.push_back(c);
      } else if (tok[0] == "track" && tok.size() >= 4) {
        DissolveTrack t;
        t.from_shot = tok[1];
        t.to_shot = tok[2];
        char* end = nullptr;
        long n = std::strtol(tok[3].c_str(), &end, 10);
        if (end == tok[3].c_str() || *end != '\0' || n < 0 ||
            tok.size() != 4 + 2 * static_cast<std::size_t>(n)) {
          error = "DISSOLVE_DOC_BAD_TRACK";
          return false;
        }
        for (long i = 0; i < n; ++i) {
          DissolveKeyframe k;
          double w = 0.0;
          if (!num(tok[4 + 2 * i], k.t_s) ||
              !num(tok[5 + 2 * i], w)) {
            error = "DISSOLVE_DOC_BAD_NUMBER";
            return false;
          }
          k.weight_b = static_cast<float>(w);
          t.keys.push_back(k);
        }
        doc.tracks.push_back(t);
      } else {
        error = "DISSOLVE_DOC_BAD_LINE";
        return false;
      }
    }
    if (!header) {
      error = "DISSOLVE_DOC_BAD_HEADER";
      return false;
    }
    error = doc.validate();
    return error.empty();
  }
};

struct DissolveEditor {
  DissolveDocument doc;
  std::vector<std::string> undo_stack;  // serialized snapshots
  std::vector<std::string> redo_stack;

  // Commit a candidate document or roll back by name.
  std::string commit(DissolveDocument candidate) {
    std::string e = candidate.validate();
    if (!e.empty()) return e;
    std::string ser_error;
    std::string before = doc.serialize(&ser_error);
    if (!ser_error.empty()) return ser_error;
    candidate.serialize(&ser_error);
    if (!ser_error.empty()) return ser_error;
    undo_stack.push_back(before);
    redo_stack.clear();
    doc = std::move(candidate);
    return "";
  }
  std::string add_track(DissolveTrack track) {
    DissolveDocument c = doc;
    c.tracks.push_back(std::move(track));
    return commit(std::move(c));
  }
  std::string remove_track(std::size_t index) {
    if (index >= doc.tracks.size())
      return "DISSOLVE_DOC_TRACK_INDEX";
    DissolveDocument c = doc;
    c.tracks.erase(c.tracks.begin() +
                   static_cast<std::ptrdiff_t>(index));
    return commit(std::move(c));
  }
  std::string move_key(std::size_t track, std::size_t key, double t_s,
                       float weight_b) {
    if (track >= doc.tracks.size() ||
        key >= doc.tracks[track].keys.size())
      return "DISSOLVE_DOC_KEY_INDEX";
    DissolveDocument c = doc;
    c.tracks[track].keys[key].t_s = t_s;
    c.tracks[track].keys[key].weight_b = weight_b;
    return commit(std::move(c));
  }
  std::string add_cut(CameraCut cut) {
    DissolveDocument c = doc;
    c.cuts.push_back(std::move(cut));
    return commit(std::move(c));
  }
  bool undo() {
    if (undo_stack.empty()) return false;
    std::string cur = doc.serialize();
    DissolveDocument prev;
    std::string e;
    if (!DissolveDocument::parse(undo_stack.back(), prev, e))
      return false;
    undo_stack.pop_back();
    redo_stack.push_back(cur);
    doc = std::move(prev);
    return true;
  }
  bool redo() {
    if (redo_stack.empty()) return false;
    std::string cur = doc.serialize();
    DissolveDocument next;
    std::string e;
    if (!DissolveDocument::parse(redo_stack.back(), next, e))
      return false;
    redo_stack.pop_back();
    undo_stack.push_back(cur);
    doc = std::move(next);
    return true;
  }
};

// ============================ M11+ ==========================
// Sculpted ice mesh: icosphere subdivided, vertices
// displaced along the radius by deterministic value-noise
// fBm, then K cutting planes clamp outlying vertices onto
// the plane, producing flat facets (the Diamond Beach ice
// look: worn rounded mass + sharp planar faces). Flat
// per-triangle normals. Seeded and deterministic; this is
// procedural geometry replacing the box stand-in, not a
// formal art asset (formal_assets stays 0).
struct IceSculptParams {
  int subdivisions = 3;        // 20 * 4^n triangles
  float radius_m = 0.55f;
  Vec3 ellipsoid{1.25f, 0.72f, 0.95f};  // axis scales
  float noise_amp = 0.16f;     // radial displacement fraction
  float noise_freq = 2.6f;
  int cut_planes = 7;
  float cut_depth = 0.82f;     // plane offset / max radius
  std::uint32_t seed = 7;
};
struct IceSculptStats {
  std::size_t triangles = 0;
  std::size_t vertices = 0;
  std::size_t facet_triangles = 0;  // normal on a cut plane
  double volume_m3 = 0.0;
  Vec3 bbox_min{}, bbox_max{};
};

inline float ice_hash01(std::int32_t x, std::int32_t y,
                        std::int32_t z, std::uint32_t seed) {
  std::uint32_t h = seed * 2654435761u +
                    static_cast<std::uint32_t>(x) * 0x8da6b343u +
                    static_cast<std::uint32_t>(y) * 0xd8163841u +
                    static_cast<std::uint32_t>(z) * 0xcb1ab31fu;
  h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12;
  h *= 0x297a2d39u; h ^= h >> 15;
  return static_cast<float>(h & 0xffffffu) / 16777216.0f;
}
inline float ice_value_noise(Vec3 p, std::uint32_t seed) {
  const std::int32_t ix = static_cast<std::int32_t>(std::floor(p.x));
  const std::int32_t iy = static_cast<std::int32_t>(std::floor(p.y));
  const std::int32_t iz = static_cast<std::int32_t>(std::floor(p.z));
  auto smooth = [](float t) { return t * t * (3.0f - 2.0f * t); };
  const float fx = smooth(p.x - ix), fy = smooth(p.y - iy),
              fz = smooth(p.z - iz);
  float v = 0.0f;
  for (int dz = 0; dz <= 1; ++dz)
    for (int dy = 0; dy <= 1; ++dy)
      for (int dx = 0; dx <= 1; ++dx) {
        const float w = (dx ? fx : 1.0f - fx) *
                        (dy ? fy : 1.0f - fy) *
                        (dz ? fz : 1.0f - fz);
        v += w * ice_hash01(ix + dx, iy + dy, iz + dz, seed);
      }
  return v;  // [0,1]
}
inline float ice_fbm(Vec3 p, std::uint32_t seed) {
  float sum = 0.0f, amp = 0.55f;
  for (int o = 0; o < 3; ++o) {
    sum += amp * ice_value_noise(p, seed + o * 101u);
    p = p * 2.13f + Vec3{5.2f, 1.3f, 2.8f};
    amp *= 0.5f;
  }
  return sum / 0.9625f;  // ~[0,1]
}

// Build one sculpted ice chunk centred at `pos` (ground
// contact: lowest vertex sits at pos.y). Deterministic
// for fixed params; triangle count = 20 * 4^subdivisions.
inline IceSculptStats build_sculpted_ice(
    Vec3 pos, const IceSculptParams& p, std::uint32_t material,
    std::vector<render::SoftTriangle>& tris) {
  IceSculptStats st;
  if (p.subdivisions < 0 || p.subdivisions > 5 ||
      !(p.radius_m > 0.0f))
    return st;
  // Icosphere vertices/faces.
  const float t = (1.0f + std::sqrt(5.0f)) / 2.0f;
  std::vector<Vec3> verts = {
      {-1, t, 0}, {1, t, 0}, {-1, -t, 0}, {1, -t, 0},
      {0, -1, t}, {0, 1, t}, {0, -1, -t}, {0, 1, -t},
      {t, 0, -1}, {t, 0, 1}, {-t, 0, -1}, {-t, 0, 1}};
  for (Vec3& v : verts) v = v.normalized();
  std::vector<std::array<int, 3>> faces = {
      {0, 11, 5}, {0, 5, 1}, {0, 1, 7}, {0, 7, 10}, {0, 10, 11},
      {1, 5, 9}, {5, 11, 4}, {11, 10, 2}, {10, 7, 6}, {7, 1, 8},
      {3, 9, 4}, {3, 4, 2}, {3, 2, 6}, {3, 6, 8}, {3, 8, 9},
      {4, 9, 5}, {2, 4, 11}, {6, 2, 10}, {8, 6, 7}, {9, 8, 1}};
  for (int s = 0; s < p.subdivisions; ++s) {
    std::map<std::pair<int, int>, int> midpoint;
    auto mid = [&](int a, int b) {
      auto key = std::minmax(a, b);
      auto it = midpoint.find(key);
      if (it != midpoint.end()) return it->second;
      Vec3 m = ((verts[a] + verts[b]) * 0.5f).normalized();
      int idx = static_cast<int>(verts.size());
      verts.push_back(m);
      midpoint[key] = idx;
      return idx;
    };
    std::vector<std::array<int, 3>> next;
    next.reserve(faces.size() * 4);
    for (const auto& f : faces) {
      int ab = mid(f[0], f[1]), bc = mid(f[1], f[2]),
          ca = mid(f[2], f[0]);
      next.push_back({f[0], ab, ca});
      next.push_back({f[1], bc, ab});
      next.push_back({f[2], ca, bc});
      next.push_back({ab, bc, ca});
    }
    faces = std::move(next);
  }
  // Radial noise displacement + ellipsoid scale.
  std::vector<Vec3> shaped(verts.size());
  float max_r = 0.0f;
  for (std::size_t i = 0; i < verts.size(); ++i) {
    const float n = ice_fbm(verts[i] * p.noise_freq +
                                Vec3{float(p.seed % 17), 0, 0},
                            p.seed);
    const float r = p.radius_m *
                    (1.0f + p.noise_amp * (2.0f * n - 1.0f));
    Vec3 v{verts[i].x * r * p.ellipsoid.x,
           verts[i].y * r * p.ellipsoid.y,
           verts[i].z * r * p.ellipsoid.z};
    shaped[i] = v;
    max_r = std::max(max_r, v.length());
  }
  // Cutting planes: deterministic pseudo-random normals,
  // offset = cut_depth * max_r (varied per plane). Vertices
  // beyond a plane project onto it -> planar facets.
  struct Plane { Vec3 n; float d; };
  std::vector<Plane> planes;
  for (int i = 0; i < p.cut_planes; ++i) {
    Vec3 n{ice_hash01(i, 3, 5, p.seed) * 2.0f - 1.0f,
           ice_hash01(i, 7, 11, p.seed) * 1.2f - 0.25f,
           ice_hash01(i, 13, 17, p.seed) * 2.0f - 1.0f};
    if (n.length() < 1e-4f) n = Vec3{0, 1, 0};
    n = n.normalized();
    const float vary = 0.9f + 0.2f * ice_hash01(i, 19, 23, p.seed);
    planes.push_back({n, p.cut_depth * vary * max_r});
  }
  for (Vec3& v : shaped)
    for (const Plane& pl : planes) {
      const float dist = v.dot(pl.n);
      if (dist > pl.d) v = v - pl.n * (dist - pl.d);
    }
  // Ground contact + placement.
  float min_y = shaped[0].y;
  for (const Vec3& v : shaped) min_y = std::min(min_y, v.y);
  for (Vec3& v : shaped) v = pos + Vec3{v.x, v.y - min_y, v.z};
  st.vertices = shaped.size();
  st.bbox_min = st.bbox_max = shaped[0];
  for (const Vec3& v : shaped) {
    st.bbox_min.x = std::min(st.bbox_min.x, v.x);
    st.bbox_min.y = std::min(st.bbox_min.y, v.y);
    st.bbox_min.z = std::min(st.bbox_min.z, v.z);
    st.bbox_max.x = std::max(st.bbox_max.x, v.x);
    st.bbox_max.y = std::max(st.bbox_max.y, v.y);
    st.bbox_max.z = std::max(st.bbox_max.z, v.z);
  }
  double volume = 0.0;
  for (const auto& f : faces) {
    render::SoftTriangle tri;
    for (int k = 0; k < 3; ++k) {
      tri.v[k] = shaped[f[k]];
      tri.uv[k] = Vec2{0.0f, 0.0f};
    }
    Vec3 n = (tri.v[1] - tri.v[0]).cross(tri.v[2] - tri.v[0]);
    const float len = n.length();
    n = len > 1e-9f ? n * (1.0f / len) : Vec3{0, 1, 0};
    for (int k = 0; k < 3; ++k) tri.n[k] = n;
    tri.material = material;
    tri.cast_shadow = true;
    // Facet = normal aligned with a cut plane and the
    // triangle lying on that plane.
    for (const Plane& pl : planes) {
      if (std::abs(n.dot(pl.n)) > 0.999f &&
          std::abs((tri.v[0] - pos).dot(pl.n) -
                   (pl.d - min_y * pl.n.y)) < 0.02f) {
        ++st.facet_triangles;
        break;
      }
    }
    volume += static_cast<double>(
        (tri.v[0] - pos).dot((tri.v[1] - pos).cross(tri.v[2] - pos))) /
        6.0;
    tris.push_back(tri);
    ++st.triangles;
  }
  st.volume_m3 = std::abs(volume);
  return st;
}

// Grass-card wind sway. Vertex offset grows with height
// fraction squared (base pinned), direction fixed, phase
// = integer cycles over the loop period plus a spatial
// phase per tuft, so offset(t) == offset(t + loop) and
// the 16 s promo loop closes with no sway jump. Gust
// envelope also uses integer cycles.
struct GrassWindParams {
  float amplitude_m = 0.06f;
  Vec3 direction{1.0f, 0.0f, 0.35f};  // normalized inside
  double loop_s = 16.0;
  int cycles_per_loop = 5;    // sway cycles per loop
  int gust_cycles = 2;        // envelope cycles per loop
  float spatial_freq = 0.35f; // phase cycles per metre
};

inline Vec3 grass_wind_offset(Vec3 tuft_pos, float height_frac,
                              double t_s, const GrassWindParams& p) {
  if (!(p.loop_s > 0.0) || height_frac <= 0.0f) return Vec3{};
  const double spatial =
      (tuft_pos.x * 0.8 + tuft_pos.z * 0.6) * p.spatial_freq;
  auto fract = [](double x) { return x - std::floor(x); };
  const double phase = fract(t_s / p.loop_s * p.cycles_per_loop +
                             spatial);
  const double gust_phase =
      fract(t_s / p.loop_s * p.gust_cycles + spatial * 0.5);
  const double gust = 0.55 + 0.45 * std::sin(6.283185307179586 *
                                             gust_phase);
  const double sway = std::sin(6.283185307179586 * phase) * gust;
  const float h = std::min(height_frac, 1.0f);
  const float mag = p.amplitude_m * h * h *
                    static_cast<float>(sway);
  Vec3 dir = p.direction.normalized();
  return dir * mag;
}

// Apply wind to a span of grass-card triangles built by
// build_grass_blade_cards for one tuft at ground_y with
// blade height height_m (height fraction from vertex y).
inline void apply_grass_wind(std::vector<render::SoftTriangle>& tris,
                             std::size_t begin, std::size_t end,
                             Vec3 tuft_pos, float ground_y,
                             float height_m, double t_s,
                             const GrassWindParams& p) {
  if (!(height_m > 0.0f)) return;
  end = std::min(end, tris.size());
  for (std::size_t i = begin; i < end; ++i)
    for (int k = 0; k < 3; ++k) {
      const float hf = (tris[i].v[k].y - ground_y) / height_m;
      tris[i].v[k] = tris[i].v[k] +
                     grass_wind_offset(tuft_pos, hf, t_s, p);
    }
}

}  // namespace wf::milestone
