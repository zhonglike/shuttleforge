// Shuttleforge M10+/M11+ advance, ninth cut (2026-12-25
// late, based on advance8). Data-layer pieces only:
//
//  M10+: AudioClockSync -- the audio sample count is the
//      master clock; video frame PTS are aligned to it.
//      The audio device clock may run fast/slow by a
//      stated ppm drift, which is corrected in the model
//      (counted samples -> true media seconds). Each
//      present tick yields a named decision: PRESENT,
//      DROP_FRAME (video behind audio by more than the
//      hard threshold, half a frame by default),
//      REPEAT_FRAME (video ahead by more than the hard
//      threshold), or RATE_TRIM (inside the hard band
//      but outside the trim band: present the next frame
//      and suggest a small playback-rate factor). A
//      scripted sample-position sequence replays to a
//      deterministic hash. No real audio device, no
//      vsync, no GPU presentation (NOT_VERIFIED beyond
//      this model); the caller supplies sample positions.
//
//  M11+: FormalAssetGate -- the import gate the advance8
//      Diamond Beach requirement list (10 entries, all
//      REQUIRED_NOT_PRESENT) was waiting for. A candidate
//      is registered PRESENT_GATE_PASSED only if every
//      check passes: requirement id exists, licence route
//      matches the list, format / triangle / texture /
//      LOD spec is within budget, the licence file exists
//      and is non-empty, the asset file exists and is
//      non-empty, and its SHA-256 equals the declared
//      digest. File access goes through an injected
//      reader (filesystem by default, fakes/temp files in
//      tests). A candidate marked synthetic is refused
//      by name (SYNTHETIC_NOT_FORMAL) before any other
//      check: placeholders can never become formal, so
//      formal_assets_present stays 0 until a real asset
//      with a real licence passes. Nothing in this header
//      is, or fabricates, a formal asset.
//
// CPU software layer only. Real GPU / audio device
// NOT_VERIFIED; carrier 0/4, template 0/7, READY NONE,
// M7 gate untouched.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance8.h"

namespace wf::milestone {

// ============================ M10+ ==========================
// Audio-master clock sync model.
enum class AudioSyncDecision {
  Present,
  DropFrame,
  RepeatFrame,
  RateTrim,
};
inline const char* audio_sync_decision_name(
    AudioSyncDecision d) {
  switch (d) {
    case AudioSyncDecision::Present: return "PRESENT";
    case AudioSyncDecision::DropFrame: return "DROP_FRAME";
    case AudioSyncDecision::RepeatFrame: return "REPEAT_FRAME";
    case AudioSyncDecision::RateTrim: return "RATE_TRIM";
  }
  return "?";
}

struct AudioSyncConfig {
  double sample_rate = 48000.0;  // Hz, audio master clock
  double fps = 24.0;             // video frame rate
  // Audio device clock error: +ppm = device counts
  // samples faster than nominal, so N counted samples
  // are N / (sample_rate * (1 + ppm/1e6)) true seconds.
  double drift_ppm = 0.0;
  // |sync error| beyond this (frames) asks for a rate
  // trim; beyond hard_threshold_frames it drops/repeats.
  double trim_threshold_frames = 0.1;
  double hard_threshold_frames = 0.5;  // half a frame
};

struct AudioSyncSample {
  std::string error;
  std::int64_t frame = 0;  // frame to present now
  AudioSyncDecision decision = AudioSyncDecision::Present;
  // Drift-corrected audio-master position, in frames.
  double position_frames = 0.0;
  // position minus the frame that was due next, before
  // this tick's decision (the decision basis, frames).
  double sync_error_frames = 0.0;
  // Signed distance from the position to the nearest
  // frame boundary, in samples and milliseconds.
  double phase_error_samples = 0.0;
  double phase_error_ms = 0.0;
  // Suggested playback-rate factor (1.0 unless RATE_TRIM
  // or a late-but-not-dropping present); clamped +-5%.
  double suggested_rate_factor = 1.0;
  std::int64_t dropped_frames = 0;  // skipped by this tick
  bool ok() const { return error.empty(); }
};

class AudioClockSync {
 public:
  explicit AudioClockSync(AudioSyncConfig config = {})
      : config_(config) {
    if (!std::isfinite(config_.sample_rate) ||
        config_.sample_rate <= 0.0) {
      error_ = "AUDIO_SYNC_SAMPLE_RATE_INVALID";
      return;
    }
    if (!std::isfinite(config_.fps) || config_.fps <= 0.0) {
      error_ = "AUDIO_SYNC_FPS_INVALID";
      return;
    }
    if (!std::isfinite(config_.drift_ppm) ||
        std::abs(config_.drift_ppm) >= 1.0e6) {
      error_ = "AUDIO_SYNC_DRIFT_INVALID";
      return;
    }
    if (!std::isfinite(config_.trim_threshold_frames) ||
        !std::isfinite(config_.hard_threshold_frames) ||
        config_.trim_threshold_frames <= 0.0 ||
        config_.hard_threshold_frames <=
            config_.trim_threshold_frames) {
      error_ = "AUDIO_SYNC_THRESHOLD_INVALID";
      return;
    }
  }

  bool ok() const { return error_.empty(); }
  const std::string& error() const { return error_; }
  const AudioSyncConfig& config() const { return config_; }
  double samples_per_frame() const {
    return config_.sample_rate / config_.fps;
  }
  std::int64_t next_frame() const { return next_frame_; }
  std::int64_t last_presented_frame() const {
    return last_presented_;
  }
  std::int64_t total_dropped() const { return total_dropped_; }
  std::int64_t total_repeated() const {
    return total_repeated_;
  }

  // Drift-corrected frame position for a counted audio
  // sample position. Negative positions are a named
  // refusal (error set, position 0), never clamped.
  double position_frames_at(std::int64_t audio_samples,
                            std::string* error_out) const {
    if (!ok()) {
      if (error_out) *error_out = error_;
      return 0.0;
    }
    if (audio_samples < 0) {
      if (error_out)
        *error_out = "AUDIO_SYNC_SAMPLE_POSITION_NEGATIVE";
      return 0.0;
    }
    if (error_out) *error_out = "";
    const double true_seconds =
        static_cast<double>(audio_samples) /
        (config_.sample_rate *
         (1.0 + config_.drift_ppm / 1.0e6));
    return true_seconds * config_.fps;
  }

  // Stateless query: which frame is due at this audio
  // position, and how far the position sits from the
  // nearest frame boundary (phase error, samples + ms).
  AudioSyncSample frame_at(std::int64_t audio_samples) const {
    AudioSyncSample out;
    std::string err;
    const double p = position_frames_at(audio_samples, &err);
    if (!err.empty()) {
      out.error = err;
      return out;
    }
    fill_phase(out, p);
    out.frame = static_cast<std::int64_t>(std::floor(p));
    out.sync_error_frames =
        p - static_cast<double>(out.frame);
    return out;
  }

  // One present tick (caller calls this per vsync with
  // the current audio sample position; no device or
  // vsync is touched here). Audio positions must not go
  // backwards; a regression is named and state is kept.
  AudioSyncSample present(std::int64_t audio_samples) {
    AudioSyncSample out;
    std::string err;
    const double p = position_frames_at(audio_samples, &err);
    if (!err.empty()) {
      out.error = err;
      return out;
    }
    if (have_position_ && audio_samples < last_samples_) {
      out.error = "AUDIO_SYNC_SAMPLE_POSITION_REGRESSED";
      return out;
    }
    have_position_ = true;
    last_samples_ = audio_samples;
    fill_phase(out, p);
    const double sync_err =
        p - static_cast<double>(next_frame_);
    out.sync_error_frames = sync_err;
    const std::int64_t due =
        static_cast<std::int64_t>(std::floor(p));
    if (sync_err > config_.hard_threshold_frames &&
        due > next_frame_) {
      // Video behind audio: skip the stale frames and
      // present the frame the audio clock says is due.
      out.decision = AudioSyncDecision::DropFrame;
      out.dropped_frames = due - next_frame_;
      total_dropped_ += out.dropped_frames;
      out.frame = due;
      next_frame_ = due + 1;
    } else if (sync_err < -config_.hard_threshold_frames &&
               last_presented_ >= 0) {
      // Video ahead of audio: hold the previous frame.
      out.decision = AudioSyncDecision::RepeatFrame;
      out.frame = last_presented_;
      ++total_repeated_;
    } else if (std::abs(sync_err) >
               config_.trim_threshold_frames) {
      // Inside the hard band (or late within the due
      // frame, where nothing can be dropped): present
      // the next frame and trim the rate towards sync.
      // Positive error = video behind = speed up.
      out.decision = AudioSyncDecision::RateTrim;
      out.frame = next_frame_;
      out.suggested_rate_factor =
          std::clamp(1.0 + 0.1 * sync_err, 0.95, 1.05);
      ++next_frame_;
    } else {
      out.decision = AudioSyncDecision::Present;
      out.frame = next_frame_;
      ++next_frame_;
    }
    if (out.decision != AudioSyncDecision::RepeatFrame)
      last_presented_ = out.frame;
    return out;
  }

 private:
  void fill_phase(AudioSyncSample& out, double p) const {
    out.position_frames = p;
    const double nearest = std::floor(p + 0.5);
    out.phase_error_samples =
        (p - nearest) * samples_per_frame();
    out.phase_error_ms =
        out.phase_error_samples / config_.sample_rate * 1000.0;
  }

  AudioSyncConfig config_;
  std::string error_;
  std::int64_t next_frame_ = 0;
  std::int64_t last_presented_ = -1;
  std::int64_t last_samples_ = 0;
  bool have_position_ = false;
  std::int64_t total_dropped_ = 0;
  std::int64_t total_repeated_ = 0;
};

// Deterministic replay of a scripted present-tick
// sequence: same config + same positions -> same frames,
// decisions and hash; changing the drift changes the
// hash (phase error is mixed in, quantized).
struct AudioSyncReplayResult {
  std::string error;
  std::vector<std::int64_t> frames;
  std::vector<AudioSyncDecision> decisions;
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};
inline AudioSyncReplayResult replay_audio_sync(
    const AudioSyncConfig& config,
    const std::vector<std::int64_t>& sample_positions) {
  AudioSyncReplayResult out;
  AudioClockSync sync(config);
  if (!sync.ok()) {
    out.error = sync.error();
    return out;
  }
  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&h](std::uint64_t v) {
    h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
  };
  for (std::int64_t pos : sample_positions) {
    AudioSyncSample s = sync.present(pos);
    if (!s.ok()) {
      out.error = s.error;
      return out;
    }
    out.frames.push_back(s.frame);
    out.decisions.push_back(s.decision);
    mix(static_cast<std::uint64_t>(s.frame));
    mix(static_cast<std::uint64_t>(s.decision));
    mix(static_cast<std::uint64_t>(
        std::llround(s.phase_error_samples * 1000.0)));
    mix(static_cast<std::uint64_t>(
        std::llround(s.suggested_rate_factor * 1.0e6)));
    mix(static_cast<std::uint64_t>(s.dropped_frames));
  }
  out.hash = h;
  return out;
}

// ============================ M11+ ==========================
// SHA-256 (FIPS 180-4), self-contained in this header so
// the gate stays single-TU with zero external deps. The
// engine's canonical implementation is wf::sha256 in
// core/sha256.h (src/core/sha256.cpp); this copy is
// verified against the standard "abc" / empty vectors
// in tests and must agree with it byte for byte.
namespace formal_gate_detail {
inline std::uint32_t rotr32(std::uint32_t x, int n) {
  return (x >> n) | (x << (32 - n));
}
}  // namespace formal_gate_detail

inline std::string formal_asset_sha256_hex(
    const std::uint8_t* data, std::size_t size) {
  using formal_gate_detail::rotr32;
  static const std::uint32_t k[64] = {
      0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u,
      0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
      0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
      0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
      0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu,
      0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
      0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u,
      0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
      0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
      0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
      0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u,
      0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
      0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u,
      0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
      0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
      0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u};
  std::uint32_t state[8] = {0x6a09e667u, 0xbb67ae85u,
                            0x3c6ef372u, 0xa54ff53au,
                            0x510e527fu, 0x9b05688cu,
                            0x1f83d9abu, 0x5be0cd19u};
  std::vector<std::uint8_t> msg;
  if (size > 0) msg.assign(data, data + size);
  const std::uint64_t bit_len =
      static_cast<std::uint64_t>(size) * 8u;
  msg.push_back(0x80u);
  while (msg.size() % 64 != 56) msg.push_back(0u);
  for (int i = 7; i >= 0; --i)
    msg.push_back(
        static_cast<std::uint8_t>(bit_len >> (i * 8)));
  for (std::size_t block = 0; block < msg.size();
       block += 64) {
    std::uint32_t w[64];
    for (int i = 0; i < 16; ++i) {
      const std::size_t o = block + static_cast<std::size_t>(i) * 4;
      w[i] = (static_cast<std::uint32_t>(msg[o]) << 24) |
             (static_cast<std::uint32_t>(msg[o + 1]) << 16) |
             (static_cast<std::uint32_t>(msg[o + 2]) << 8) |
             static_cast<std::uint32_t>(msg[o + 3]);
    }
    for (int i = 16; i < 64; ++i) {
      const std::uint32_t s0 = rotr32(w[i - 15], 7) ^
                               rotr32(w[i - 15], 18) ^
                               (w[i - 15] >> 3);
      const std::uint32_t s1 = rotr32(w[i - 2], 17) ^
                               rotr32(w[i - 2], 19) ^
                               (w[i - 2] >> 10);
      w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    std::uint32_t a = state[0], b = state[1], c = state[2],
                  d = state[3], e = state[4], f = state[5],
                  g = state[6], hh = state[7];
    for (int i = 0; i < 64; ++i) {
      const std::uint32_t s1 =
          rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
      const std::uint32_t ch = (e & f) ^ (~e & g);
      const std::uint32_t t1 = hh + s1 + ch + k[i] + w[i];
      const std::uint32_t s0 =
          rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
      const std::uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
      const std::uint32_t t2 = s0 + maj;
      hh = g; g = f; f = e; e = d + t1;
      d = c; c = b; b = a; a = t1 + t2;
    }
    state[0] += a; state[1] += b; state[2] += c;
    state[3] += d; state[4] += e; state[5] += f;
    state[6] += g; state[7] += hh;
  }
  std::string out;
  char buf[9];
  for (std::uint32_t v : state) {
    std::snprintf(buf, sizeof(buf), "%08x", v);
    out += buf;
  }
  return out;
}
inline std::string formal_asset_sha256_hex(
    const std::string& bytes) {
  return formal_asset_sha256_hex(
      reinterpret_cast<const std::uint8_t*>(bytes.data()),
      bytes.size());
}
inline bool formal_gate_is_sha256_hex(const std::string& s) {
  if (s.size() != 64) return false;
  for (char c : s) {
    const bool ok = (c >= '0' && c <= '9') ||
                    (c >= 'a' && c <= 'f');
    if (!ok) return false;
  }
  return true;
}

// Injected file access: return false when the file is
// missing/unreadable; on success fill `out` (may be
// empty -- emptiness is its own named refusal).
using FormalGateFileReader =
    std::function<bool(const std::string& path,
                       std::vector<std::uint8_t>& out)>;
inline bool formal_gate_read_file_fs(
    const std::string& path, std::vector<std::uint8_t>& out) {
  std::ifstream in(path, std::ios::binary);
  if (!in) return false;
  out.assign(std::istreambuf_iterator<char>(in),
             std::istreambuf_iterator<char>());
  return !in.bad();
}

struct FormalAssetCandidate {
  std::string requirement_id;
  std::string asset_path;
  std::string licence_path;  // licence/NOTICE file on disk
  std::string declared_sha256_hex;  // digest of asset file
  std::string format;               // glb / png / wav / hdr
  int triangles = 0;
  int texture_px = 0;   // longest texture edge
  int lod_levels = 0;   // incl. LOD0
  AssetLicenceRoute route = AssetLicenceRoute::DownloadCc0;
  // Test/placeholder material must say so; the gate
  // refuses synthetic candidates by name, always.
  bool synthetic = false;
};
struct FormalAssetRegistration {
  std::string requirement_id;
  std::string asset_path;
  std::string licence_path;
  std::string sha256_hex;
  AssetLicenceRoute route = AssetLicenceRoute::DownloadCc0;
};

class FormalAssetGate {
 public:
  explicit FormalAssetGate(
      std::vector<FormalAssetRequirement> requirements =
          diamond_beach_formal_requirements(),
      FormalGateFileReader reader = formal_gate_read_file_fs)
      : requirements_(std::move(requirements)),
        reader_(std::move(reader)) {
    error_ = validate_formal_requirements(requirements_);
    if (error_.empty() && !reader_)
      error_ = "FORMAL_GATE_READER_MISSING";
  }

  bool ok() const { return error_.empty(); }
  const std::string& error() const { return error_; }
  const std::vector<FormalAssetRequirement>& requirements()
      const {
    return requirements_;
  }
  const std::vector<FormalAssetRegistration>& registrations()
      const {
    return registrations_;
  }
  int present_count() const {
    return formal_assets_present(requirements_);
  }
  bool is_present(const std::string& requirement_id) const {
    for (const FormalAssetRequirement& r : requirements_)
      if (r.id == requirement_id)
        return r.status == "PRESENT_GATE_PASSED";
    return false;
  }

  // Register one candidate. Every refusal is named and
  // leaves the requirement REQUIRED_NOT_PRESENT (present
  // count unchanged); only a full pass flips the status
  // and appends a registration record.
  std::string register_candidate(
      const FormalAssetCandidate& cand) {
    if (!ok()) return error_;
    // Synthetic material is refused first and outright:
    // no combination of valid-looking fields can launder
    // a placeholder into a formal asset.
    if (cand.synthetic)
      return "SYNTHETIC_NOT_FORMAL:" + cand.requirement_id;
    FormalAssetRequirement* req = nullptr;
    for (FormalAssetRequirement& r : requirements_)
      if (r.id == cand.requirement_id) req = &r;
    if (req == nullptr)
      return "FORMAL_GATE_REQUIREMENT_UNKNOWN:" +
             cand.requirement_id;
    if (req->status == "PRESENT_GATE_PASSED")
      return "FORMAL_GATE_ALREADY_PRESENT:" + req->id;
    if (cand.route != req->route)
      return "FORMAL_GATE_LICENCE_ROUTE_MISMATCH:" + req->id +
             ":expected=" +
             asset_licence_route_name(req->route) +
             ":got=" + asset_licence_route_name(cand.route);
    if (cand.format != req->format)
      return "FORMAL_GATE_FORMAT_MISMATCH:" + req->id +
             ":expected=" + req->format +
             ":got=" + cand.format;
    if (req->max_triangles > 0) {
      if (cand.triangles <= 0)
        return "FORMAL_GATE_TRIANGLES_MISSING:" + req->id;
      if (cand.triangles > req->max_triangles)
        return "FORMAL_GATE_TRIANGLE_BUDGET_EXCEEDED:" +
               req->id;
    }
    if (req->texture_px > 0) {
      if (cand.texture_px <= 0)
        return "FORMAL_GATE_TEXTURE_MISSING:" + req->id;
      if (cand.texture_px > req->texture_px)
        return "FORMAL_GATE_TEXTURE_BUDGET_EXCEEDED:" +
               req->id;
    }
    if (cand.lod_levels < req->lod_levels)
      return "FORMAL_GATE_LOD_INSUFFICIENT:" + req->id;
    if (!formal_gate_is_sha256_hex(cand.declared_sha256_hex))
      return "FORMAL_GATE_SHA256_DECLARED_INVALID:" + req->id;
    std::vector<std::uint8_t> licence;
    if (!reader_(cand.licence_path, licence))
      return "FORMAL_GATE_LICENCE_FILE_MISSING:" +
             cand.licence_path;
    if (licence.empty())
      return "FORMAL_GATE_LICENCE_FILE_EMPTY:" +
             cand.licence_path;
    std::vector<std::uint8_t> asset;
    if (!reader_(cand.asset_path, asset))
      return "FORMAL_GATE_ASSET_FILE_MISSING:" +
             cand.asset_path;
    if (asset.empty())
      return "FORMAL_GATE_ASSET_FILE_EMPTY:" + cand.asset_path;
    const std::string digest =
        formal_asset_sha256_hex(asset.data(), asset.size());
    if (digest != cand.declared_sha256_hex)
      return "FORMAL_GATE_SHA256_MISMATCH:" + req->id;
    req->status = "PRESENT_GATE_PASSED";
    registrations_.push_back({req->id, cand.asset_path,
                              cand.licence_path, digest,
                              cand.route});
    return "";
  }

 private:
  std::vector<FormalAssetRequirement> requirements_;
  FormalGateFileReader reader_;
  std::vector<FormalAssetRegistration> registrations_;
  std::string error_;
};

}  // namespace wf::milestone
