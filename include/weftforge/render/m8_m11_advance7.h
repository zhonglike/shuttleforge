// Shuttleforge M9/M10+/M11+ advance, seventh cut
// (2026-12-25 late, based on advance6).
//
//  M9: automatic complexity reallocation when a GOP
//      budget overruns the strict-VBV cap. Spike GOPs are
//      clamped to cap, the freed excess is redistributed
//      to unclamped GOPs in proportion to complexity
//      (water-filling: a receiver that would itself cross
//      cap is clamped and the remainder re-spread), total
//      bits and the keyframe grid are preserved exactly
//      (integer bits, largest-remainder rounding), and an
//      infeasible total (sum allocation > sum cap) is a
//      named refusal, never a silent over-cap table.
//  M10+: merged dissolve playback execution over real
//      pixel streams: per-frame shot pair / weight / cut
//      events from evaluate_dissolve_document drive a
//      linear-light (sRGB EOTF) two-frame blend. Endpoints
//      are byte-exact copies, hard cuts switch on the
//      exact event frame, the composited sequence hashes
//      deterministically (double run identical, moved
//      weight key changes the hash).
//  M11+: ice translucency parameters (thickness +
//      per-channel absorption sigma) bound into the
//      existing material graph (render/material_graph.h)
//      as Constant parameter nodes: thickness is the live
//      exponent of a Power node over a Vec3 exp(-sigma)
//      constant, multiplied by sun*strength into the
//      PbrOutput emissive slot, so graph CPU evaluation
//      really computes sun*strength*exp(-sigma*thickness).
//      Honesty: PbrParams has no thickness/transmission
//      slot and there is no per-channel exp node, so sigma
//      enters encoded as exp(-sigma) and the binding
//      struct below is the parameter source of truth
//      (rebuild on change); NOT wired to the graph editor
//      UI, RHI or GPU. Grass weather becomes an integer-
//      cycle periodic function of time (speed / direction
//      / gust), including a loop-periodic mid-loop weather
//      change schedule, so t and t+16 s agree by
//      construction; a one-off permanent change is NOT
//      loop-closed and is not claimed to be.
//      formal_assets stays 0.
//
// CPU software layer only. Real GPU NOT_VERIFIED;
// carrier 0/4, template 0/7, READY NONE, M7 gate
// untouched (canonical excepted; memory gate closed).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance6.h"
#include "weftforge/render/material_graph.h"

namespace wf::milestone {

// ============================ M9 ============================
// Per-GOP budget reallocation under strict-VBV caps.
//
// Algorithm (water-filling, exact integer conservation):
//   1. GOPs allocated over cap are clamped to cap; their
//      excess forms a pool.
//   2. The pool is spread over unclamped GOPs in
//      proportion to complexity. Any receiver whose share
//      would push it over cap is clamped to cap instead
//      and the leftover pool is re-spread over the rest.
//      Repeat until the pool is placed or no receiver is
//      left (only possible when total > total cap, which
//      is refused up front by name).
//   3. Double shares are floored and the remaining bits
//      handed out one by one by largest fractional
//      remainder, never crossing a cap, so the integer
//      table sums to the original total exactly.
// Keyframe grid preservation is structural: rows keep
// gop_index / first_frame / frame_count verbatim; only
// bits move between GOPs. No overrun in = identity out.
struct GopReallocInput {
  int gop_index = 0;
  int first_frame = 0;
  int frame_count = 0;
  double complexity = 1.0;  // >0, relative weight
  std::int64_t allocated_bits = 0;
  std::int64_t cap_bits = 0;
};
struct GopReallocRow {
  int gop_index = 0;
  int first_frame = 0;
  int frame_count = 0;
  double complexity = 1.0;
  std::int64_t before_bits = 0;
  std::int64_t after_bits = 0;
  std::int64_t cap_bits = 0;
  bool clamped = false;  // was over cap, pressed to cap
  bool filled = false;   // receiver pressed up to cap
};
struct GopReallocResult {
  std::string error;  // named, empty = ok
  std::vector<GopReallocRow> rows;
  std::int64_t total_before_bits = 0;
  std::int64_t total_after_bits = 0;
  std::int64_t total_cap_bits = 0;
  std::int64_t moved_bits = 0;  // excess taken from spikes
  bool ok() const { return error.empty(); }
  bool all_within_cap() const {
    for (const GopReallocRow& r : rows)
      if (r.after_bits > r.cap_bits || r.after_bits < 0)
        return false;
    return ok();
  }
};

inline GopReallocResult vbv_reallocate_gop_budgets(
    const std::vector<GopReallocInput>& in) {
  GopReallocResult out;
  if (in.empty()) {
    out.error = "VBV_REALLOC_INPUT_EMPTY";
    return out;
  }
  for (std::size_t i = 0; i < in.size(); ++i) {
    const GopReallocInput& g = in[i];
    if (g.frame_count <= 0 || g.first_frame < 0 ||
        g.allocated_bits < 0 || g.cap_bits < 0 ||
        !(g.complexity > 0.0) || !std::isfinite(g.complexity)) {
      out.error = "VBV_REALLOC_INPUT_INVALID:gop" +
                  std::to_string(g.gop_index);
      return out;
    }
    if (i > 0 && (g.gop_index <= in[i - 1].gop_index ||
                  g.first_frame <
                      in[i - 1].first_frame +
                          in[i - 1].frame_count)) {
      // Grid must be ordered and non-overlapping; moving
      // bits must never move a keyframe boundary.
      out.error = "VBV_REALLOC_GRID_INVALID:gop" +
                  std::to_string(g.gop_index);
      return out;
    }
    out.total_before_bits += g.allocated_bits;
    out.total_cap_bits += g.cap_bits;
  }
  if (out.total_before_bits > out.total_cap_bits) {
    char buf[192];
    std::snprintf(buf, sizeof(buf),
                  "VBV_REALLOC_INFEASIBLE_TOTAL_EXCEEDS_CAP:"
                  "total=%lld cap=%lld",
                  static_cast<long long>(out.total_before_bits),
                  static_cast<long long>(out.total_cap_bits));
    out.error = buf;
    return out;
  }

  const std::size_t n = in.size();
  std::vector<double> after(n);
  std::vector<bool> clamped(n, false), filled(n, false),
      locked(n, false);
  double pool = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    if (in[i].allocated_bits > in[i].cap_bits) {
      after[i] = static_cast<double>(in[i].cap_bits);
      pool += static_cast<double>(in[i].allocated_bits -
                                  in[i].cap_bits);
      clamped[i] = locked[i] = true;
    } else {
      after[i] = static_cast<double>(in[i].allocated_bits);
    }
  }
  out.moved_bits = static_cast<std::int64_t>(std::llround(pool));

  // Water-filling rounds.
  while (pool > 1e-9) {
    double weight_sum = 0.0;
    for (std::size_t i = 0; i < n; ++i)
      if (!locked[i]) weight_sum += in[i].complexity;
    if (weight_sum <= 0.0) {
      // Unreachable given the total<=cap precheck; named
      // anyway rather than emitting an over-cap table.
      out.error = "VBV_REALLOC_NO_RECEIVER";
      out.rows.clear();
      return out;
    }
    bool any_clamped_this_round = false;
    for (std::size_t i = 0; i < n; ++i) {
      if (locked[i]) continue;
      const double share = pool * in[i].complexity / weight_sum;
      const double headroom =
          static_cast<double>(in[i].cap_bits) - after[i];
      if (share > headroom + 1e-9) {
        any_clamped_this_round = true;
        break;
      }
    }
    if (!any_clamped_this_round) {
      for (std::size_t i = 0; i < n; ++i)
        if (!locked[i])
          after[i] += pool * in[i].complexity / weight_sum;
      pool = 0.0;
      break;
    }
    // Clamp only the receivers that overflow this round,
    // deduct what they absorbed, re-spread the rest.
    for (std::size_t i = 0; i < n; ++i) {
      if (locked[i]) continue;
      const double share = pool * in[i].complexity / weight_sum;
      const double headroom =
          static_cast<double>(in[i].cap_bits) - after[i];
      if (share > headroom + 1e-9) {
        after[i] = static_cast<double>(in[i].cap_bits);
        pool -= headroom;
        filled[i] = locked[i] = true;
      }
    }
  }

  // Exact integer conservation: floor + largest remainder,
  // a +1 only where it stays within cap.
  std::vector<std::int64_t> bits(n);
  std::int64_t floored = 0;
  for (std::size_t i = 0; i < n; ++i) {
    bits[i] = static_cast<std::int64_t>(std::floor(after[i] + 1e-9));
    if (bits[i] > in[i].cap_bits) bits[i] = in[i].cap_bits;
    floored += bits[i];
  }
  std::int64_t remainder = out.total_before_bits - floored;
  std::vector<std::size_t> order(n);
  for (std::size_t i = 0; i < n; ++i) order[i] = i;
  std::sort(order.begin(), order.end(), [&](std::size_t a,
                                            std::size_t b) {
    const double fa = after[a] - std::floor(after[a] + 1e-9);
    const double fb = after[b] - std::floor(after[b] + 1e-9);
    if (fa != fb) return fa > fb;
    return a < b;  // deterministic tie-break
  });
  for (std::size_t idx : order) {
    if (remainder <= 0) break;
    if (bits[idx] < in[idx].cap_bits) {
      bits[idx] += 1;
      remainder -= 1;
    }
  }
  if (remainder != 0) {
    out.error = "VBV_REALLOC_ROUNDING_STUCK";
    out.rows.clear();
    return out;
  }

  for (std::size_t i = 0; i < n; ++i) {
    GopReallocRow row;
    row.gop_index = in[i].gop_index;
    row.first_frame = in[i].first_frame;
    row.frame_count = in[i].frame_count;
    row.complexity = in[i].complexity;
    row.before_bits = in[i].allocated_bits;
    row.after_bits = bits[i];
    row.cap_bits = in[i].cap_bits;
    row.clamped = clamped[i];
    row.filled = filled[i];
    out.total_after_bits += bits[i];
    out.rows.push_back(row);
  }
  return out;
}

// Plan-level entry: derive per-GOP complexity (sum of
// per-frame complexity, uniform 1.0 when unspecified),
// allocation and strict cap from the sixth-cut budget
// table, then reallocate. Grid comes from the plan.
inline GopReallocResult vbv_reallocate_plan(
    const EncodeRequest& req, const EncodePlan& plan,
    const FfmpegVbvProfile& profile) {
  const GopBitsTable table = vbv_budget_table(req, plan, profile);
  if (!table.error.empty()) {
    GopReallocResult out;
    out.error = table.error;
    return out;
  }
  std::vector<GopReallocInput> in;
  for (const GopBitsRow& r : table.rows) {
    GopReallocInput g;
    g.gop_index = r.gop_index;
    g.first_frame = r.first_frame;
    g.frame_count = r.frame_count;
    g.allocated_bits = r.budget_bits;
    g.cap_bits = r.cap_bits;
    double c = 0.0;
    for (int f = r.first_frame; f < r.first_frame + r.frame_count;
         ++f)
      c += req.complexity.empty()
               ? 1.0
               : static_cast<double>(
                     req.complexity[static_cast<std::size_t>(f)]);
    g.complexity = c;
    in.push_back(g);
  }
  return vbv_reallocate_gop_budgets(in);
}

// Apply a reallocation back onto per-frame budgets: each
// GOP's frames scale proportionally to their old budget
// (largest-remainder integer split), kinds / gop_index /
// indices untouched, per-GOP sums equal after_bits and
// the plan total is conserved. Returns false (plan copy
// untouched in `out` on error string) on mismatch.
inline std::string vbv_apply_realloc_to_plan(
    const EncodePlan& plan, const GopReallocResult& realloc,
    EncodePlan& out) {
  if (!realloc.ok()) return realloc.error;
  out = plan;
  for (const GopReallocRow& row : realloc.rows) {
    std::vector<std::size_t> idx;
    std::int64_t old_sum = 0;
    for (std::size_t i = 0; i < out.frames.size(); ++i)
      if (out.frames[i].gop_index == row.gop_index) {
        idx.push_back(i);
        old_sum += out.frames[i].bits_budget;
      }
    if (static_cast<int>(idx.size()) != row.frame_count ||
        idx.empty() ||
        out.frames[idx.front()].index != row.first_frame)
      return "VBV_REALLOC_APPLY_GRID_MISMATCH:gop" +
             std::to_string(row.gop_index);
    if (old_sum == row.after_bits) continue;
    std::vector<double> share(idx.size());
    std::int64_t floored = 0;
    for (std::size_t k = 0; k < idx.size(); ++k) {
      share[k] = old_sum > 0
                     ? static_cast<double>(row.after_bits) *
                           static_cast<double>(
                               out.frames[idx[k]].bits_budget) /
                           static_cast<double>(old_sum)
                     : static_cast<double>(row.after_bits) /
                           static_cast<double>(idx.size());
      const std::int64_t b =
          static_cast<std::int64_t>(std::floor(share[k] + 1e-9));
      out.frames[idx[k]].bits_budget = b;
      floored += b;
    }
    std::int64_t remainder = row.after_bits - floored;
    std::vector<std::size_t> order(idx.size());
    for (std::size_t k = 0; k < idx.size(); ++k) order[k] = k;
    std::sort(order.begin(), order.end(),
              [&](std::size_t a, std::size_t b) {
                const double fa = share[a] - std::floor(share[a]);
                const double fb = share[b] - std::floor(share[b]);
                if (fa != fb) return fa > fb;
                return a < b;
              });
    for (std::size_t k : order) {
      if (remainder <= 0) break;
      out.frames[idx[k]].bits_budget += 1;
      remainder -= 1;
    }
    if (remainder != 0)
      return "VBV_REALLOC_APPLY_ROUNDING_STUCK:gop" +
             std::to_string(row.gop_index);
  }
  std::int64_t total = 0;
  for (const PlannedFrame& f : out.frames) total += f.bits_budget;
  out.total_video_bits = total;
  return "";
}

// ============================ M10+ ==========================
// Dissolve playback execution over pixel streams. Frames
// are packed RGB8 (sRGB-encoded bytes); blending happens
// in linear light via the sRGB EOTF, endpoints shortcut
// to byte-exact copies so weight 0 / 1 and hard cuts
// reproduce the source frame bit for bit.
struct RgbFrame {
  int width = 0;
  int height = 0;
  std::vector<std::uint8_t> rgb;  // width*height*3
  bool valid() const {
    return width > 0 && height > 0 &&
           rgb.size() == static_cast<std::size_t>(width) *
                             static_cast<std::size_t>(height) * 3u;
  }
};

// srgb_byte_to_linear / linear_to_srgb_byte: exact sRGB
// EOTF pair from advance3, reused (byte round-trip exact).

struct BlendResult {
  std::string error;
  RgbFrame frame;
  bool ok() const { return error.empty(); }
};

inline BlendResult blend_frames_linear(const RgbFrame& a,
                                       const RgbFrame& b,
                                       float weight_b) {
  BlendResult out;
  if (!a.valid() || !b.valid()) {
    out.error = "BLEND_FRAME_SIZE_INVALID";
    return out;
  }
  if (a.width != b.width || a.height != b.height) {
    out.error = "BLEND_DIMENSION_MISMATCH";
    return out;
  }
  if (!(weight_b >= 0.0f && weight_b <= 1.0f)) {
    out.error = "BLEND_WEIGHT_OUT_OF_RANGE";
    return out;
  }
  if (weight_b == 0.0f) {  // endpoint: byte-exact
    out.frame = a;
    return out;
  }
  if (weight_b == 1.0f) {
    out.frame = b;
    return out;
  }
  out.frame.width = a.width;
  out.frame.height = a.height;
  out.frame.rgb.resize(a.rgb.size());
  const float wa = 1.0f - weight_b;
  for (std::size_t i = 0; i < a.rgb.size(); ++i) {
    const float lin = wa * srgb_byte_to_linear(a.rgb[i]) +
                      weight_b * srgb_byte_to_linear(b.rgb[i]);
    out.frame.rgb[i] = linear_to_srgb_byte(lin);
  }
  return out;
}

// Deterministic synthetic shot frame (gradient + checker
// + per-shot hue offset + frame-index stripe) so playback
// execution is testable without formal assets
// (formal_assets stays 0; this is a test pattern, not art).
inline RgbFrame synthetic_shot_frame(const std::string& shot,
                                     int width, int height,
                                     int frame_index) {
  RgbFrame f;
  f.width = width;
  f.height = height;
  f.rgb.resize(static_cast<std::size_t>(width) *
               static_cast<std::size_t>(height) * 3u);
  std::uint32_t seed = 2166136261u;
  for (char ch : shot) {
    seed ^= static_cast<std::uint8_t>(ch);
    seed *= 16777619u;
  }
  const int ro = static_cast<int>(seed & 0x7fu);
  const int go = static_cast<int>((seed >> 8) & 0x7fu);
  const int bo = static_cast<int>((seed >> 16) & 0x7fu);
  for (int y = 0; y < height; ++y)
    for (int x = 0; x < width; ++x) {
      const std::size_t o =
          (static_cast<std::size_t>(y) * width + x) * 3u;
      const int checker = ((x / 8) + (y / 8)) & 1 ? 36 : 0;
      const int stripe = (x == (frame_index % std::max(1, width)))
                             ? 90
                             : 0;
      auto clampb = [](int v) {
        return static_cast<std::uint8_t>(std::clamp(v, 0, 255));
      };
      f.rgb[o] = clampb(ro + (width > 1 ? x * 110 / (width - 1)
                                        : 0) +
                        checker + stripe);
      f.rgb[o + 1] = clampb(go + (height > 1
                                      ? y * 110 / (height - 1)
                                      : 0) +
                            checker);
      f.rgb[o + 2] = clampb(bo + ((x + y) * 60 /
                                  std::max(1, width + height)) +
                            stripe);
    }
  return f;
}

struct ShotFrameStream {
  std::string shot;
  std::vector<RgbFrame> frames;  // looped by frame % size
};
struct DissolveExecution {
  std::string error;
  std::vector<RgbFrame> frames;
  std::vector<std::uint64_t> frame_hashes;
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

inline std::uint64_t rgb_frame_hash(const RgbFrame& f) {
  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&h](std::uint64_t v) {
    h ^= v & 0xffu;
    h *= 1099511628211ull;
  };
  mix(static_cast<std::uint64_t>(f.width));
  mix(static_cast<std::uint64_t>(f.height));
  for (std::uint8_t v : f.rgb) mix(v);
  return h;
}

// Execute merged playback: dissolve document evaluation
// (shot pair / weight / events per frame) composited over
// the named shot streams. Source frame index is
// frame % stream size (looping source, stated). A hard
// cut frame already carries the new shot in shot_a, so
// the switch is exact on the event frame; dissolve end
// frame likewise carries only the new shot.
inline DissolveExecution execute_dissolve_playback(
    const DissolveDocument& doc, double fps, int frame_count,
    const std::string& initial_shot,
    const std::vector<ShotFrameStream>& streams) {
  DissolveExecution out;
  const DissolvePlayback pb =
      evaluate_dissolve_document(doc, fps, frame_count,
                                 initial_shot);
  if (!pb.ok()) {
    out.error = pb.error;
    return out;
  }
  auto find_stream = [&](const std::string& shot)
      -> const ShotFrameStream* {
    for (const ShotFrameStream& s : streams)
      if (s.shot == shot) return &s;
    return nullptr;
  };
  std::uint64_t h = 1469598103934665603ull;
  for (const DissolveFrameState& st : pb.frames) {
    const ShotFrameStream* sa = find_stream(st.shot_a);
    if (sa == nullptr) {
      out.error = "BLEND_SHOT_MISSING:" + st.shot_a;
      out.frames.clear();
      return out;
    }
    if (sa->frames.empty()) {
      out.error = "BLEND_SHOT_EMPTY:" + st.shot_a;
      out.frames.clear();
      return out;
    }
    const RgbFrame& fa =
        sa->frames[static_cast<std::size_t>(st.frame) %
                   sa->frames.size()];
    RgbFrame composited;
    if (st.dissolving && st.weight_b > 0.0f) {
      const ShotFrameStream* sb = find_stream(st.shot_b);
      if (sb == nullptr) {
        out.error = "BLEND_SHOT_MISSING:" + st.shot_b;
        out.frames.clear();
        return out;
      }
      if (sb->frames.empty()) {
        out.error = "BLEND_SHOT_EMPTY:" + st.shot_b;
        out.frames.clear();
        return out;
      }
      const RgbFrame& fb =
          sb->frames[static_cast<std::size_t>(st.frame) %
                     sb->frames.size()];
      BlendResult br = blend_frames_linear(fa, fb, st.weight_b);
      if (!br.ok()) {
        out.error = br.error;
        out.frames.clear();
        return out;
      }
      composited = std::move(br.frame);
    } else {
      if (!fa.valid()) {
        out.error = "BLEND_FRAME_SIZE_INVALID";
        out.frames.clear();
        return out;
      }
      composited = fa;  // single shot / weight 0: byte-exact
    }
    const std::uint64_t fh = rgb_frame_hash(composited);
    out.frame_hashes.push_back(fh);
    h ^= fh + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
    h ^= static_cast<std::uint64_t>(
             std::llround(st.weight_b * 100000.0f)) +
         static_cast<std::uint64_t>(st.frame) *
             0xbf58476d1ce4e5b9ull;
    out.frames.push_back(std::move(composited));
  }
  out.hash = h;
  return out;
}

// ============================ M11+ ==========================
// Ice material parameters bound into the material graph.
// Node layout (ids fixed, editor-inspectable):
//   1 Constant Vec3  base_albedo        -> PbrOutput.0
//   2 Constant Scalar roughness         -> PbrOutput.1
//   3 Constant Vec3  exp(-sigma)        -> Power.0
//   4 Constant Scalar thickness_m       -> Power.1 (live)
//   5 Power          exp(-sigma)^thick = exp(-sigma*thick)
//   6 Constant Vec3  sun_color*strength -> Multiply.1
//   7 Multiply       transmission tint  -> PbrOutput.4
//   8 PbrOutput
// Graph CPU evaluation therefore computes the absorption
// term for real; it is the ungated material term (the
// advance6 shade additionally gates by view/sun geometry
// and the thickness proxy). Sigma has no per-channel exp
// node to enter raw, hence the exp(-sigma) encoding;
// changing any parameter rebuilds the graph from this
// binding, which is the source of truth. NOT connected
// to the graph editor UI / RHI / GPU (NOT_VERIFIED).
struct IceMaterialParams {
  float thickness_m = 0.85f;             // chord / max depth
  Vec3 sigma_per_m{2.6f, 1.15f, 0.55f};  // per channel, R first
  Vec3 base_albedo{0.72f, 0.84f, 0.92f};
  float roughness = 0.32f;
  Vec3 sun_color{1.0f, 0.82f, 0.62f};
  float transmission_strength = 1.35f;
  float wrap = 0.45f;
  Vec3 ambient{0.20f, 0.26f, 0.34f};

  std::string validate() const {
    auto bad3 = [](Vec3 v) {
      return !std::isfinite(v.x) || !std::isfinite(v.y) ||
             !std::isfinite(v.z);
    };
    if (!(thickness_m >= 0.0f) || !std::isfinite(thickness_m) ||
        sigma_per_m.x < 0.0f || sigma_per_m.y < 0.0f ||
        sigma_per_m.z < 0.0f || bad3(sigma_per_m) ||
        bad3(base_albedo) || bad3(sun_color) || bad3(ambient) ||
        !(roughness >= 0.0f && roughness <= 1.0f) ||
        !(transmission_strength >= 0.0f) ||
        !std::isfinite(transmission_strength) ||
        !(wrap >= 0.0f && wrap <= 1.0f))
      return "ICE_MATERIAL_PARAM_INVALID";
    return "";
  }
  // Per-channel Beer-Lambert absorption at full thickness.
  Vec3 absorption() const {
    return {std::exp(-sigma_per_m.x * thickness_m),
            std::exp(-sigma_per_m.y * thickness_m),
            std::exp(-sigma_per_m.z * thickness_m)};
  }
  IceTranslucencyParams to_shade_params() const {
    IceTranslucencyParams p;
    p.sigma_per_m = sigma_per_m;
    p.max_thickness_m = thickness_m;
    p.transmission_strength = transmission_strength;
    p.wrap = wrap;
    p.sun_color = sun_color;
    p.ambient = ambient;
    p.base_albedo = base_albedo;
    return p;
  }
};

struct IceMaterialBinding {
  std::string error;
  IceMaterialParams params;
  render::MaterialGraph graph;
  // Parameter node ids (fixed layout above).
  static constexpr std::uint32_t kAlbedoNode = 1;
  static constexpr std::uint32_t kRoughnessNode = 2;
  static constexpr std::uint32_t kExpNegSigmaNode = 3;
  static constexpr std::uint32_t kThicknessNode = 4;
  static constexpr std::uint32_t kPowerNode = 5;
  static constexpr std::uint32_t kSunStrengthNode = 6;
  static constexpr std::uint32_t kMultiplyNode = 7;
  static constexpr std::uint32_t kOutputNode = 8;
  bool ok() const { return error.empty(); }
};

inline IceMaterialBinding make_ice_material_binding(
    const IceMaterialParams& p) {
  IceMaterialBinding out;
  out.params = p;
  out.error = p.validate();
  if (!out.error.empty()) return out;
  using namespace render;
  auto constant = [](std::uint32_t id, MatType type, float x,
                     float y, float z) {
    MatNode node;
    node.id = id;
    node.kind = MatNodeKind::Constant;
    node.params.const_type = type;
    node.params.const_value = {x, y, z, 0.0f};
    return node;
  };
  auto add = [&](MatNode node) {
    if (out.graph.add_node(std::move(node)) != MatError::Ok)
      out.error = "ICE_MATERIAL_GRAPH_BUILD_FAILED";
  };
  add(constant(IceMaterialBinding::kAlbedoNode, MatType::Vec3,
               p.base_albedo.x, p.base_albedo.y, p.base_albedo.z));
  add(constant(IceMaterialBinding::kRoughnessNode,
               MatType::Scalar, p.roughness, 0.0f, 0.0f));
  add(constant(IceMaterialBinding::kExpNegSigmaNode, MatType::Vec3,
               std::exp(-p.sigma_per_m.x),
               std::exp(-p.sigma_per_m.y),
               std::exp(-p.sigma_per_m.z)));
  add(constant(IceMaterialBinding::kThicknessNode, MatType::Scalar,
               p.thickness_m, 0.0f, 0.0f));
  MatNode power;
  power.id = IceMaterialBinding::kPowerNode;
  power.kind = MatNodeKind::Power;
  add(power);
  add(constant(IceMaterialBinding::kSunStrengthNode, MatType::Vec3,
               p.sun_color.x * p.transmission_strength,
               p.sun_color.y * p.transmission_strength,
               p.sun_color.z * p.transmission_strength));
  MatNode mul;
  mul.id = IceMaterialBinding::kMultiplyNode;
  mul.kind = MatNodeKind::Multiply;
  add(mul);
  MatNode output;
  output.id = IceMaterialBinding::kOutputNode;
  output.kind = MatNodeKind::PbrOutput;
  add(output);
  auto connect = [&](std::uint32_t from, std::uint32_t to,
                     std::size_t slot) {
    if (out.graph.connect(from, to, slot) != MatError::Ok)
      out.error = "ICE_MATERIAL_GRAPH_BUILD_FAILED";
  };
  connect(IceMaterialBinding::kExpNegSigmaNode,
          IceMaterialBinding::kPowerNode, 0);
  connect(IceMaterialBinding::kThicknessNode,
          IceMaterialBinding::kPowerNode, 1);
  connect(IceMaterialBinding::kPowerNode,
          IceMaterialBinding::kMultiplyNode, 0);
  connect(IceMaterialBinding::kSunStrengthNode,
          IceMaterialBinding::kMultiplyNode, 1);
  connect(IceMaterialBinding::kAlbedoNode,
          IceMaterialBinding::kOutputNode, 0);
  connect(IceMaterialBinding::kRoughnessNode,
          IceMaterialBinding::kOutputNode, 1);
  connect(IceMaterialBinding::kMultiplyNode,
          IceMaterialBinding::kOutputNode, 4);
  if (out.error.empty() &&
      out.graph.validate() != MatError::Ok)
    out.error = "ICE_MATERIAL_GRAPH_INVALID";
  return out;
}

// Full shade through the material parameters (advance6
// geometry gating on top of the same thickness/sigma).
inline Vec3 ice_material_shade(const IceMaterialParams& p,
                               Vec3 normal, Vec3 view_dir,
                               Vec3 sun_dir) {
  return ice_translucency_shade(normal, view_dir, sun_dir,
                                p.to_shade_params());
}

// ---- Grass weather as an integer-cycle periodic function
// Wind speed / direction / gust depth are sinusoids with
// an integer number of cycles per loop, sampled through
// the loop phase fract(t/loop). Hence sample(t) ==
// sample(t+loop) up to floating phase reduction (<1e-6,
// asserted in tests at many points), for any t, including
// negative. A mid-loop weather change is expressed as a
// loop-periodic segment schedule (the change repeats at
// the same phase every loop): closure still holds, but
// the segment boundary is a step (closure is not
// continuity, stated). A one-off permanent change cannot
// be loop-closed and is not offered here.
struct WeatherLoopParams {
  double loop_s = 16.0;
  float base_speed_ms = 4.0f;
  float speed_swing_ms = 2.0f;
  int speed_cycles = 2;      // integer cycles per loop
  double speed_phase = 0.0;  // radians
  float base_dir_rad = 0.7f;
  float dir_swing_rad = 0.35f;
  int dir_cycles = 1;
  double dir_phase = 1.1;
  float gust_base = 0.35f;   // gust depth 0..0.95
  float gust_swing = 0.20f;
  int gust_cycles = 3;
  double gust_phase = 2.2;

  std::string validate() const {
    if (!(loop_s > 0.0) || !std::isfinite(loop_s) ||
        !(base_speed_ms >= 0.0f) || !(speed_swing_ms >= 0.0f) ||
        speed_cycles < 0 || dir_cycles < 0 || gust_cycles < 0 ||
        !std::isfinite(base_dir_rad) ||
        !(dir_swing_rad >= 0.0f) || !(gust_base >= 0.0f) ||
        !(gust_swing >= 0.0f))
      return "WEATHER_LOOP_PARAM_INVALID";
    return "";
  }
};

struct WeatherWindSample {
  float wind_speed_ms = 0.0f;
  float wind_dir_rad = 0.0f;
  float gust_depth = 0.0f;      // 0..0.95
  float amplitude_m = 0.0f;     // grass sway amplitude
  Vec3 direction{1.0f, 0.0f, 0.0f};
  int cycles_per_loop = 0;      // sway cycles (integer)
  int gust_cycles = 0;          // envelope cycles (integer)
};

// Sway amplitude vs wind speed: same mapping as
// grass_wind_from_weather, monotone non-decreasing in
// speed (linear until the cap).
inline float weather_wind_amplitude(float speed_ms,
                                    const WeatherWindMapping& m =
                                        WeatherWindMapping{}) {
  return std::min(m.max_amplitude_m,
                  m.base_amplitude_m +
                      m.amplitude_per_ms *
                          std::max(0.0f, speed_ms));
}

inline WeatherWindSample weather_wind_sample_at(
    double t_s, const WeatherLoopParams& p,
    const WeatherWindMapping& m = WeatherWindMapping{}) {
  WeatherWindSample s;
  const double phase = (p.loop_s > 0.0)
                           ? (t_s / p.loop_s -
                              std::floor(t_s / p.loop_s))
                           : 0.0;
  const double two_pi = 6.283185307179586;
  const double speed =
      static_cast<double>(p.base_speed_ms) +
      static_cast<double>(p.speed_swing_ms) *
          std::sin(two_pi * p.speed_cycles * phase +
                   p.speed_phase);
  s.wind_speed_ms = static_cast<float>(std::max(0.0, speed));
  s.wind_dir_rad = static_cast<float>(
      static_cast<double>(p.base_dir_rad) +
      static_cast<double>(p.dir_swing_rad) *
          std::sin(two_pi * p.dir_cycles * phase + p.dir_phase));
  const double gust =
      static_cast<double>(p.gust_base) +
      static_cast<double>(p.gust_swing) *
          (0.5 + 0.5 * std::sin(two_pi * p.gust_cycles * phase +
                                p.gust_phase));
  s.gust_depth =
      static_cast<float>(std::clamp(gust, 0.0, 0.95));
  s.amplitude_m = weather_wind_amplitude(s.wind_speed_ms, m);
  s.direction = Vec3{std::cos(s.wind_dir_rad), 0.0f,
                     std::sin(s.wind_dir_rad)};
  // Integer sway/gust cycles from the advance6 mapping at
  // the sampled speed: equal speed at t+loop => equal
  // cycles => offset phase closes too.
  world::WeatherParams w;
  w.wind_speed_ms = s.wind_speed_ms;
  w.wind_dir_rad = s.wind_dir_rad;
  const GrassWindParams g = grass_wind_from_weather(w, m);
  s.cycles_per_loop = g.cycles_per_loop;
  s.gust_cycles = g.gust_cycles;
  return s;
}

// Loop-periodic weather-change schedule: segments keyed
// by start phase in [0,1); the active segment at phase q
// is the last with start_phase <= q, wrapping to the last
// segment of the previous loop. Same phase every loop =>
// same weather => closure survives mid-loop changes.
struct PeriodicWeatherSchedule {
  struct Segment {
    double start_phase = 0.0;  // [0,1)
    WeatherLoopParams params;
  };
  double loop_s = 16.0;
  std::vector<Segment> segments;  // sorted by start_phase

  std::string validate() const {
    if (!(loop_s > 0.0) || segments.empty())
      return "WEATHER_SCHEDULE_INVALID";
    for (std::size_t i = 0; i < segments.size(); ++i) {
      const Segment& s = segments[i];
      if (!(s.start_phase >= 0.0 && s.start_phase < 1.0) ||
          std::abs(s.params.loop_s - loop_s) > 1e-9 ||
          !s.params.validate().empty())
        return "WEATHER_SCHEDULE_INVALID";
      if (i > 0 && !(s.start_phase > segments[i - 1].start_phase))
        return "WEATHER_SCHEDULE_INVALID";
    }
    return "";
  }
  const WeatherLoopParams& params_at(double t_s) const {
    const double q = t_s / loop_s - std::floor(t_s / loop_s);
    const Segment* active = &segments.back();  // wrap
    for (const Segment& s : segments)
      if (s.start_phase <= q) active = &s;
    return active->params;
  }
  WeatherWindSample sample_at(
      double t_s, const WeatherWindMapping& m =
                      WeatherWindMapping{}) const {
    return weather_wind_sample_at(t_s, params_at(t_s), m);
  }
};

// Grass offset under periodic weather. Weather repeats
// every loop and the advance6 offset uses integer cycles
// at the sampled speed, so offset(t) == offset(t+loop)
// (asserted <1e-6). Note the sampled gust_depth above is
// the weather-level envelope parameter; the offset's own
// gust envelope still comes from grass_wind_offset_weather
// (speed-derived depth) -- both are loop-periodic.
inline Vec3 grass_wind_offset_periodic(
    Vec3 tuft_pos, float height_frac, double t_s,
    const PeriodicWeatherSchedule& schedule,
    const WeatherWindMapping& m = WeatherWindMapping{}) {
  const WeatherWindSample s = schedule.sample_at(t_s, m);
  world::WeatherParams w;
  w.wind_speed_ms = s.wind_speed_ms;
  w.wind_dir_rad = s.wind_dir_rad;
  WeatherWindMapping mm = m;
  mm.loop_s = schedule.loop_s;
  return grass_wind_offset_weather(tuft_pos, height_frac, t_s, w,
                                   mm);
}

}  // namespace wf::milestone
