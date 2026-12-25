#pragma once

// Shuttleforge deterministic replay data layer (2026-12-25,
// clean-room). Records abstract input per tick (the same
// action vocabulary as input_actions.h: digital actions +
// analog axes, quantized), sparse full-state keyframe blobs
// supplied by the game, and a hash chain over keyframe
// state hashes so playback divergence is reported by tick
// instead of silently drifting.
//
// Format relationships (do not confuse the three):
//  - Save (world/save_versioning.h): full state document
//    for resuming play; versioned + migrated.
//  - Replication snapshot (net/replication.h): network
//    delta of entity fields vs an acknowledged baseline.
//  - Replay (this file): deterministic input stream +
//    opaque keyframe state blobs (game-defined; a save
//    payload may be embedded verbatim) + hash chain.
//    Playback re-simulates; it does not store per-tick
//    world state and cannot resume a non-deterministic
//    simulation bit-exactly. Determinism of the game sim
//    is the caller's contract, verified here only via
//    the keyframe hash chain.
//
// Scope honesty: data layer only. No file I/O policy, no
// compression beyond delta+RLE input coding, no editor
// timeline UI (M10 Timeline is the authoring side; a
// replay can feed its frame_plan but is not wired to it),
// no real game recorded yet. carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED unchanged.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

namespace wf::replay {

enum class ReplayError {
  Ok,
  BadMagic,
  UnsupportedVersion,
  Truncated,
  CrcMismatch,
  BadChannelTable,
  BadKeyframe,
  HashChainBroken,
  MissingKeyframeState,
  UnexpectedKeyframeState,
  FrameShapeMismatch,
  EmptyReplay,
  SeekOutOfRange,
  InvalidConfig,
};

inline const char* to_string(ReplayError e) {
  switch (e) {
    case ReplayError::Ok: return "Ok";
    case ReplayError::BadMagic: return "BadMagic";
    case ReplayError::UnsupportedVersion: return "UnsupportedVersion";
    case ReplayError::Truncated: return "Truncated";
    case ReplayError::CrcMismatch: return "CrcMismatch";
    case ReplayError::BadChannelTable: return "BadChannelTable";
    case ReplayError::BadKeyframe: return "BadKeyframe";
    case ReplayError::HashChainBroken: return "HashChainBroken";
    case ReplayError::MissingKeyframeState: return "MissingKeyframeState";
    case ReplayError::UnexpectedKeyframeState:
      return "UnexpectedKeyframeState";
    case ReplayError::FrameShapeMismatch: return "FrameShapeMismatch";
    case ReplayError::EmptyReplay: return "EmptyReplay";
    case ReplayError::SeekOutOfRange: return "SeekOutOfRange";
    case ReplayError::InvalidConfig: return "InvalidConfig";
  }
  return "Unknown";
}

enum class ChannelKind : std::uint8_t { Digital = 0, Analog1D = 1,
                                        Analog2D = 2 };

struct Channel {
  std::string name;  // action name, e.g. "move", "jump"
  ChannelKind kind = ChannelKind::Digital;
};

// One tick of abstract input. Digital actions are bits in
// channel order (<=64). Analog components (1 per Analog1D,
// 2 per Analog2D, channel order) are quantized to int16
// in [-32767, 32767] representing [-1, 1]; look deltas
// beyond that range must be scaled by the caller before
// recording (documented, never silently wrapped: the
// quantizer clamps).
struct InputFrame {
  std::uint64_t digital = 0;
  std::vector<std::int16_t> analog;
  bool operator==(const InputFrame& o) const {
    return digital == o.digital && analog == o.analog;
  }
};

inline std::int16_t quantize_axis(float v) {
  if (!std::isfinite(v)) return 0;
  const float c = std::clamp(v, -1.0f, 1.0f);
  return static_cast<std::int16_t>(std::lround(c * 32767.0f));
}
inline float dequantize_axis(std::int16_t q) {
  return static_cast<float>(q) / 32767.0f;
}

inline std::size_t analog_component_count(
    const std::vector<Channel>& channels) {
  std::size_t n = 0;
  for (const auto& c : channels)
    n += c.kind == ChannelKind::Analog1D ? 1
         : c.kind == ChannelKind::Analog2D ? 2 : 0;
  return n;
}
inline std::size_t digital_channel_count(
    const std::vector<Channel>& channels) {
  std::size_t n = 0;
  for (const auto& c : channels)
    if (c.kind == ChannelKind::Digital) ++n;
  return n;
}

struct Keyframe {
  std::uint64_t tick = 0;
  std::vector<std::uint8_t> state;  // opaque game blob
  std::uint64_t state_hash = 0;     // caller-computed
  std::uint64_t chain_hash = 0;     // fnv(prev_chain, tick, state_hash)
};

inline std::uint64_t chain_step(std::uint64_t prev, std::uint64_t tick,
                                std::uint64_t state_hash) {
  std::uint64_t h = prev ^ 1469598103934665603ull;
  auto mix = [&h](std::uint64_t v) {
    for (int i = 0; i < 8; ++i) {
      h ^= (v >> (i * 8)) & 0xffu;
      h *= 1099511628211ull;
    }
  };
  mix(tick);
  mix(state_hash);
  return h;
}

namespace detail {
inline std::uint32_t crc32(const std::uint8_t* data, std::size_t n) {
  std::uint32_t crc = 0xffffffffu;
  for (std::size_t i = 0; i < n; ++i) {
    crc ^= data[i];
    for (int k = 0; k < 8; ++k)
      crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
  }
  return crc ^ 0xffffffffu;
}
struct Writer {
  std::vector<std::uint8_t> out;
  void u8(std::uint8_t v) { out.push_back(v); }
  void u16(std::uint16_t v) {
    out.push_back(v & 0xff); out.push_back((v >> 8) & 0xff);
  }
  void u32(std::uint32_t v) {
    for (int i = 0; i < 4; ++i) out.push_back((v >> (i * 8)) & 0xff);
  }
  void u64(std::uint64_t v) {
    for (int i = 0; i < 8; ++i) out.push_back((v >> (i * 8)) & 0xff);
  }
  void varint(std::uint64_t v) {
    while (v >= 0x80) { out.push_back((v & 0x7f) | 0x80); v >>= 7; }
    out.push_back(static_cast<std::uint8_t>(v));
  }
  void zigzag(std::int64_t v) {
    varint(static_cast<std::uint64_t>((v << 1) ^ (v >> 63)));
  }
  void bytes(const void* p, std::size_t n) {
    const auto* b = static_cast<const std::uint8_t*>(p);
    out.insert(out.end(), b, b + n);
  }
  void str(const std::string& s) {
    varint(s.size());
    bytes(s.data(), s.size());
  }
};
struct Reader {
  const std::uint8_t* p = nullptr;
  std::size_t n = 0;
  std::size_t pos = 0;
  bool ok = true;
  std::uint8_t u8() {
    if (pos + 1 > n) { ok = false; return 0; }
    return p[pos++];
  }
  std::uint16_t u16() {
    std::uint16_t v = u8();
    v |= static_cast<std::uint16_t>(u8()) << 8;
    return v;
  }
  std::uint32_t u32() {
    std::uint32_t v = 0;
    for (int i = 0; i < 4; ++i) v |= std::uint32_t(u8()) << (i * 8);
    return v;
  }
  std::uint64_t u64() {
    std::uint64_t v = 0;
    for (int i = 0; i < 8; ++i) v |= std::uint64_t(u8()) << (i * 8);
    return v;
  }
  std::uint64_t varint() {
    std::uint64_t v = 0;
    int shift = 0;
    while (true) {
      if (pos >= n || shift > 63) { ok = false; return 0; }
      const std::uint8_t b = p[pos++];
      v |= std::uint64_t(b & 0x7f) << shift;
      if (!(b & 0x80)) break;
      shift += 7;
    }
    return v;
  }
  std::int64_t zigzag() {
    const std::uint64_t v = varint();
    return static_cast<std::int64_t>((v >> 1) ^ (0 - (v & 1u)));
  }
  std::string str() {
    const std::uint64_t len = varint();
    if (!ok || len > n - pos) { ok = false; return {}; }
    std::string s(reinterpret_cast<const char*>(p + pos),
                  static_cast<std::size_t>(len));
    pos += static_cast<std::size_t>(len);
    return s;
  }
  std::vector<std::uint8_t> bytes(std::size_t len) {
    if (len > n - pos) { ok = false; return {}; }
    std::vector<std::uint8_t> v(p + pos, p + pos + len);
    pos += len;
    return v;
  }
};
}  // namespace detail

struct ReplayHeader {
  std::uint16_t format_version = 1;
  std::string engine_version;   // e.g. "0.6.0"
  std::uint64_t seed = 0;
  std::uint32_t tick_rate = 60;         // ticks per second
  std::uint64_t total_ticks = 0;
  std::uint32_t keyframe_interval = 300;
};

class Recorder {
 public:
  Recorder(std::vector<Channel> channels, std::string engine_version,
           std::uint64_t seed, std::uint32_t tick_rate,
           std::uint32_t keyframe_interval)
      : channels_(std::move(channels)),
        engine_version_(std::move(engine_version)),
        seed_(seed),
        tick_rate_(tick_rate),
        keyframe_interval_(keyframe_interval) {}

  ReplayError config_error() const {
    if (channels_.empty() || tick_rate_ == 0 || keyframe_interval_ == 0)
      return ReplayError::InvalidConfig;
    if (digital_channel_count(channels_) > 64)
      return ReplayError::BadChannelTable;
    for (std::size_t i = 0; i < channels_.size(); ++i) {
      if (channels_[i].name.empty()) return ReplayError::BadChannelTable;
      for (std::size_t j = i + 1; j < channels_.size(); ++j)
        if (channels_[i].name == channels_[j].name)
          return ReplayError::BadChannelTable;
    }
    return ReplayError::Ok;
  }

  // Record one tick in order. On keyframe ticks
  // (tick % interval == 0) the caller must supply the full
  // state blob + its hash; on other ticks both must be
  // absent. Violations are named and the frame is not
  // recorded.
  ReplayError record(const InputFrame& frame,
                     const std::vector<std::uint8_t>* keyframe_state,
                     std::uint64_t state_hash) {
    if (config_error() != ReplayError::Ok) return config_error();
    if (frame.analog.size() != analog_component_count(channels_))
      return ReplayError::FrameShapeMismatch;
    const std::uint64_t tick = frames_.size();
    const bool due = (tick % keyframe_interval_) == 0;
    if (due && keyframe_state == nullptr)
      return ReplayError::MissingKeyframeState;
    if (!due && keyframe_state != nullptr)
      return ReplayError::UnexpectedKeyframeState;
    if (due) {
      Keyframe kf;
      kf.tick = tick;
      kf.state = *keyframe_state;
      kf.state_hash = state_hash;
      kf.chain_hash = chain_step(chain_, tick, state_hash);
      chain_ = kf.chain_hash;
      keyframes_.push_back(std::move(kf));
    }
    frames_.push_back(frame);
    return ReplayError::Ok;
  }

  std::uint64_t ticks() const { return frames_.size(); }

  // Serialize: magic | version | header | channels |
  // keyframes | delta+RLE input stream | crc32(all before).
  ReplayError finalize(std::vector<std::uint8_t>& out) const {
    if (config_error() != ReplayError::Ok) return config_error();
    if (frames_.empty()) return ReplayError::EmptyReplay;
    detail::Writer w;
    w.bytes("WFRPLY", 6);
    w.u16(1);  // format version
    w.str(engine_version_);
    w.u64(seed_);
    w.u32(tick_rate_);
    w.u64(frames_.size());
    w.u32(keyframe_interval_);
    w.varint(channels_.size());
    for (const auto& c : channels_) {
      w.str(c.name);
      w.u8(static_cast<std::uint8_t>(c.kind));
    }
    w.varint(keyframes_.size());
    for (const auto& kf : keyframes_) {
      w.u64(kf.tick);
      w.u64(kf.state_hash);
      w.u64(kf.chain_hash);
      w.varint(kf.state.size());
      w.bytes(kf.state.data(), kf.state.size());
    }
    // Input stream: first frame absolute, then records:
    // tag 0 = run of N repeats of previous frame,
    // tag 1 = delta (digital xor mask varint, then zigzag
    // delta per analog component).
    detail::Writer s;
    const InputFrame& f0 = frames_[0];
    s.varint(f0.digital);
    for (std::int16_t q : f0.analog) s.zigzag(q);
    std::size_t i = 1;
    while (i < frames_.size()) {
      if (frames_[i] == frames_[i - 1]) {
        std::size_t run = 0;
        while (i + run < frames_.size() &&
               frames_[i + run] == frames_[i - 1])
          ++run;
        s.u8(0);
        s.varint(run);
        i += run;
      } else {
        s.u8(1);
        s.varint(frames_[i].digital ^ frames_[i - 1].digital);
        for (std::size_t k = 0; k < frames_[i].analog.size(); ++k)
          s.zigzag(static_cast<std::int64_t>(frames_[i].analog[k]) -
                   frames_[i - 1].analog[k]);
        ++i;
      }
    }
    w.varint(s.out.size());
    w.bytes(s.out.data(), s.out.size());
    const std::uint32_t crc =
        detail::crc32(w.out.data(), w.out.size());
    w.u32(crc);
    out = std::move(w.out);
    return ReplayError::Ok;
  }

 private:
  std::vector<Channel> channels_;
  std::string engine_version_;
  std::uint64_t seed_;
  std::uint32_t tick_rate_;
  std::uint32_t keyframe_interval_;
  std::vector<InputFrame> frames_;
  std::vector<Keyframe> keyframes_;
  std::uint64_t chain_ = 0;
};

struct ReplayData {
  ReplayHeader header;
  std::vector<Channel> channels;
  std::vector<Keyframe> keyframes;
  std::vector<InputFrame> frames;  // decoded, one per tick
};

// Parse + verify envelope. CRC covers everything before
// it; any tamper is CrcMismatch (integrity, not a
// signature). Hash chain is recomputed and must match.
inline ReplayError parse_replay(const std::vector<std::uint8_t>& bytes,
                                ReplayData& out) {
  if (bytes.size() < 6 + 2 + 4) return ReplayError::Truncated;
  if (std::memcmp(bytes.data(), "WFRPLY", 6) != 0)
    return ReplayError::BadMagic;
  const std::size_t body = bytes.size() - 4;
  detail::Reader tail{bytes.data() + body, 4, 0, true};
  const std::uint32_t stored_crc = tail.u32();
  if (detail::crc32(bytes.data(), body) != stored_crc)
    return ReplayError::CrcMismatch;
  detail::Reader r{bytes.data(), body, 6, true};
  ReplayData d;
  d.header.format_version = r.u16();
  if (d.header.format_version != 1)
    return ReplayError::UnsupportedVersion;
  d.header.engine_version = r.str();
  d.header.seed = r.u64();
  d.header.tick_rate = r.u32();
  d.header.total_ticks = r.u64();
  d.header.keyframe_interval = r.u32();
  if (!r.ok || d.header.tick_rate == 0 ||
      d.header.keyframe_interval == 0 || d.header.total_ticks == 0)
    return ReplayError::Truncated;
  const std::uint64_t nch = r.varint();
  if (!r.ok || nch == 0 || nch > 256) return ReplayError::BadChannelTable;
  for (std::uint64_t i = 0; i < nch; ++i) {
    Channel c;
    c.name = r.str();
    const std::uint8_t kind = r.u8();
    if (!r.ok || c.name.empty() || kind > 2)
      return ReplayError::BadChannelTable;
    c.kind = static_cast<ChannelKind>(kind);
    d.channels.push_back(std::move(c));
  }
  if (digital_channel_count(d.channels) > 64)
    return ReplayError::BadChannelTable;
  const std::uint64_t nkf = r.varint();
  if (!r.ok || nkf == 0) return ReplayError::BadKeyframe;
  std::uint64_t chain = 0;
  std::uint64_t prev_tick = 0;
  for (std::uint64_t i = 0; i < nkf; ++i) {
    Keyframe kf;
    kf.tick = r.u64();
    kf.state_hash = r.u64();
    kf.chain_hash = r.u64();
    const std::uint64_t len = r.varint();
    if (!r.ok || len > body) return ReplayError::BadKeyframe;
    kf.state = r.bytes(static_cast<std::size_t>(len));
    if (!r.ok) return ReplayError::Truncated;
    if (kf.tick >= d.header.total_ticks ||
        kf.tick % d.header.keyframe_interval != 0 ||
        (i > 0 && kf.tick <= prev_tick))
      return ReplayError::BadKeyframe;
    prev_tick = kf.tick;
    chain = chain_step(chain, kf.tick, kf.state_hash);
    if (chain != kf.chain_hash) return ReplayError::HashChainBroken;
    d.keyframes.push_back(std::move(kf));
  }
  if (d.keyframes.front().tick != 0) return ReplayError::BadKeyframe;
  const std::uint64_t stream_len = r.varint();
  if (!r.ok || stream_len > body - r.pos) return ReplayError::Truncated;
  detail::Reader s{r.p + r.pos, static_cast<std::size_t>(stream_len), 0,
                   true};
  const std::size_t nanalog = analog_component_count(d.channels);
  InputFrame cur;
  cur.digital = s.varint();
  cur.analog.resize(nanalog);
  for (std::size_t k = 0; k < nanalog; ++k) {
    const std::int64_t q = s.zigzag();
    if (q < -32767 || q > 32767) return ReplayError::Truncated;
    cur.analog[k] = static_cast<std::int16_t>(q);
  }
  if (!s.ok) return ReplayError::Truncated;
  d.frames.push_back(cur);
  while (d.frames.size() < d.header.total_ticks) {
    const std::uint8_t tag = s.u8();
    if (!s.ok) return ReplayError::Truncated;
    if (tag == 0) {
      const std::uint64_t run = s.varint();
      if (!s.ok || run == 0 ||
          d.frames.size() + run > d.header.total_ticks)
        return ReplayError::Truncated;
      for (std::uint64_t k = 0; k < run; ++k) d.frames.push_back(cur);
    } else if (tag == 1) {
      cur.digital ^= s.varint();
      for (std::size_t k = 0; k < nanalog; ++k) {
        const std::int64_t q =
            static_cast<std::int64_t>(cur.analog[k]) + s.zigzag();
        if (!s.ok || q < -32767 || q > 32767)
          return ReplayError::Truncated;
        cur.analog[k] = static_cast<std::int16_t>(q);
      }
      if (!s.ok) return ReplayError::Truncated;
      d.frames.push_back(cur);
    } else {
      return ReplayError::Truncated;
    }
  }
  if (s.pos != s.n) return ReplayError::Truncated;
  out = std::move(d);
  return ReplayError::Ok;
}

struct Divergence {
  std::uint64_t tick = 0;
  std::uint64_t expected_hash = 0;
  std::uint64_t actual_hash = 0;
};

struct SeekResult {
  ReplayError error = ReplayError::Ok;
  const Keyframe* keyframe = nullptr;  // restore this state
  std::uint64_t resim_from = 0;        // first input tick to replay
  std::uint64_t resim_to = 0;          // exclusive; == target tick
};

// Playback cursor over decoded replay. The game owns the
// simulation: seek() tells it which keyframe to restore
// and which input ticks to re-simulate; advance() converts
// wall time * speed into whole ticks (pause = speed 0 or
// paused flag); step_frame() is single-tick stepping.
class Player {
 public:
  explicit Player(const ReplayData& data) : data_(data) {}

  std::uint64_t tick() const { return tick_; }
  std::uint64_t total_ticks() const { return data_.header.total_ticks; }
  bool finished() const { return tick_ >= total_ticks(); }
  double speed() const { return speed_; }
  bool paused() const { return paused_; }

  ReplayError set_speed(double speed) {
    if (!std::isfinite(speed) || speed < 0.0 || speed > 16.0)
      return ReplayError::InvalidConfig;
    speed_ = speed;
    return ReplayError::Ok;
  }
  void set_paused(bool p) { paused_ = p; }

  // Frame for the current tick, then advance cursor by 1.
  // Nullopt when finished.
  std::optional<InputFrame> step_frame() {
    if (finished()) return std::nullopt;
    return data_.frames[static_cast<std::size_t>(tick_++)];
  }

  // How many ticks to simulate for dt wall seconds at the
  // current speed; advances the cursor and returns the
  // [from, to) tick range. Fractional remainder is kept.
  std::pair<std::uint64_t, std::uint64_t> advance(double dt_seconds) {
    const std::uint64_t from = tick_;
    if (paused_ || speed_ == 0.0 || !(dt_seconds > 0.0))
      return {from, from};
    accum_ += dt_seconds * speed_ * data_.header.tick_rate;
    std::uint64_t steps = static_cast<std::uint64_t>(accum_);
    accum_ -= static_cast<double>(steps);
    steps = std::min(steps, total_ticks() - tick_);
    tick_ += steps;
    return {from, tick_};
  }

  SeekResult seek(std::uint64_t target_tick) {
    SeekResult res;
    if (target_tick > total_ticks()) {
      res.error = ReplayError::SeekOutOfRange;
      return res;
    }
    const Keyframe* best = &data_.keyframes.front();
    for (const auto& kf : data_.keyframes) {
      if (kf.tick <= target_tick) best = &kf;
      else break;
    }
    res.keyframe = best;
    res.resim_from = best->tick;
    res.resim_to = target_tick;
    tick_ = target_tick;
    accum_ = 0.0;
    return res;
  }

  // During playback the game reports its state hash at
  // keyframe ticks; mismatch returns the divergence by
  // tick (expected vs actual), match / non-keyframe tick
  // returns nullopt. Non-keyframe ticks are not checked
  // (no recorded hash) -- stated, not hidden.
  std::optional<Divergence> check_state_hash(
      std::uint64_t tick, std::uint64_t actual_hash) const {
    for (const auto& kf : data_.keyframes) {
      if (kf.tick == tick) {
        if (kf.state_hash == actual_hash) return std::nullopt;
        return Divergence{tick, kf.state_hash, actual_hash};
      }
      if (kf.tick > tick) break;
    }
    return std::nullopt;
  }

 private:
  const ReplayData& data_;
  std::uint64_t tick_ = 0;
  double speed_ = 1.0;
  bool paused_ = false;
  double accum_ = 0.0;
};

}  // namespace wf::replay
