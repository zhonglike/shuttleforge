#pragma once

// Shuttleforge editor, 140th cut B group
// (2026-12-27): particle preview timeline on top
// of the 57th-cut particle panel
// (editor_particle_panel57.h) and its Niagara
// System panel (panels77 draw_particle_panel).
// Mounted as a section of that existing particle
// panel; a section, not a panel -- nothing
// registers, the app registry stays at 68
// panels, the i18n app table stays 114 entries,
// section copy is English only matching the
// panel, so the CJK merge count stays 359:
// ripple zero. EditorApp reaches the section
// through the existing particle panel dispatch;
// editor_app.cpp is unchanged.
//
// What lands:
//   1. Timeline state: duration, raw playhead
//      time, loop mode (once / loop / pingpong),
//      seed and playing flag. Raw time maps to
//      an effective preview time by a pure
//      function: once clamps at the duration and
//      reports finished, loop wraps by whole
//      cycles, pingpong reflects with a reported
//      direction. Cycle count is reported for
//      loop and pingpong.
//   2. Scrub with deterministic re-simulation:
//      scrubbing sets the playhead inside
//      [0, duration] and the preview frame is
//      re-simulated from scratch through
//      particles57 preview_frame at the mapped
//      effective time -- no accumulated state,
//      so scrubbing away and back reproduces
//      the identical particle vector and state
//      hash. The hash mixes seed, effective
//      time, emitter parameters and every
//      particle field bit for bit: same seed
//      and same effective time, same hash;
//      loop / pingpong positions that map to
//      the same effective time hash equal
//      (direction is reported, not hashed).
//   3. Seed editing: any uint64 seed is valid
//      (0 included), set directly, stepped,
//      advanced deterministically (splitmix64,
//      never rand() or wall clock) or parsed
//      from strict decimal / 0x-hex text with
//      named refusals for empty, malformed or
//      overflowing text. Changing the seed
//      changes the re-simulated particles.
//   4. Playback tick: caller-driven dt advance
//      (no wall clock in this layer). Once stops
//      at the duration and clears playing;
//      pressing play again restarts from zero.
//      Loop and pingpong keep raw time bounded
//      by folding whole periods, preserving the
//      mapped sample exactly.
//   5. Section rendering inside the particle
//      panel, replacing the old transport row:
//      play / pause / restart, loop-mode combo,
//      duration slider, seed text with apply /
//      step / next-seed, a timeline bar with
//      tick labels and a draggable playhead
//      (click or drag scrubs through the
//      transactional API), a numeric scrub
//      slider, and readouts of raw / effective
//      time, cycle, direction, finished, seed,
//      particle counts and the state hash. The
//      section returns the post-edit sample so
//      the panel canvas draws exactly the frame
//      the readouts describe. The legacy
//      ParticleState fields (preview_time_s /
//      seed / playing) stay as mirrors of the
//      timeline, and external writes to them are
//      adopted through the same validated path.
//
// Every edit is transactional: a candidate is
// validated whole and refused by name, leaving
// the timeline byte-identical. Honest gaps: the
// preview is the particles57 software_preview
// frame only; there is no timeline persistence
// to disk, no keyframed emitter parameters over
// time and no per-particle track editing. Real
// window / real click / GPU particles
// NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only). A3 is not authorised
// (a3_online_authorized=false); no claim of
// surpassing UE is made. Including this header
// needs the vendored ImGui include path; only
// .cpp files and tests include it.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below 15.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>

#include "imgui.h"
#include "weftforge/editor/editor_particle_panel57.h"

namespace wf::editor::particle140 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInParticle = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr std::size_t kAppPanelCount140 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr double kMinDurationS140 = 0.1;
inline constexpr double kMaxDurationS140 = 60.0;
inline constexpr double kDefaultDurationS140 = 4.0;
inline constexpr double kMaxRawTimeS140 = 3600.0;
inline constexpr double kMaxTickDtS140 = 10.0;
inline constexpr std::size_t kSeedTextCapacity140 = 32;

namespace par = particles57;

enum class LoopMode140 {
  Once,
  Loop,
  PingPong,
};

inline const char* loop_mode_name140(LoopMode140 mode) {
  switch (mode) {
    case LoopMode140::Once: return "once";
    case LoopMode140::Loop: return "loop";
    case LoopMode140::PingPong: return "pingpong";
  }
  return "unknown";
}

inline bool loop_mode_valid140(LoopMode140 mode) {
  return mode == LoopMode140::Once ||
         mode == LoopMode140::Loop ||
         mode == LoopMode140::PingPong;
}

namespace detail {
inline std::string err140(const char* name,
                          const std::string& detail_text) {
  return std::string("Particle140") + name + ":" +
         detail_text;
}
inline std::string num140(double value) {
  char buffer[64];
  std::snprintf(buffer, sizeof(buffer), "%.6g", value);
  return buffer;
}
inline std::uint64_t double_bits140(double value) {
  std::uint64_t bits = 0;
  static_assert(sizeof(bits) == sizeof(value),
                "double must be 64-bit");
  std::memcpy(&bits, &value, sizeof(bits));
  return bits;
}
inline std::uint64_t mix140(std::uint64_t hash,
                            std::uint64_t value) {
  hash ^= value + 0x9e3779b97f4a7c15ULL + (hash << 6) +
          (hash >> 2);
  hash *= 0xbf58476d1ce4e5b9ULL;
  return hash ^ (hash >> 29);
}
}  // namespace detail

// ---- Time mapping --------------------------------
// Pure: raw playhead time to effective preview
// time under a loop mode. Refusals are named
// and leave *out untouched.

struct MappedTime140 {
  double raw_s = 0.0;
  double effective_s = 0.0;
  std::uint64_t cycle = 0;
  int direction = 1;  // +1 forward, -1 pingpong return
  bool finished = false;  // once mode at/past duration
  bool operator==(const MappedTime140& other) const {
    return raw_s == other.raw_s &&
           effective_s == other.effective_s &&
           cycle == other.cycle &&
           direction == other.direction &&
           finished == other.finished;
  }
};

inline std::string validate_duration140(double duration_s) {
  if (!std::isfinite(duration_s) ||
      duration_s < kMinDurationS140 ||
      duration_s > kMaxDurationS140)
    return detail::err140(
        "DurationOutOfRange",
        "duration_s=" + detail::num140(duration_s) +
            ":range=" + detail::num140(kMinDurationS140) +
            ".." + detail::num140(kMaxDurationS140));
  return "";
}

inline std::string map_time140(LoopMode140 mode,
                               double duration_s,
                               double raw_s,
                               MappedTime140* out) {
  if (out == nullptr)
    return detail::err140("NullTarget", "map_time");
  if (!loop_mode_valid140(mode))
    return detail::err140(
        "LoopModeInvalid",
        "mode=" +
            std::to_string(static_cast<int>(mode)));
  const std::string duration_error =
      validate_duration140(duration_s);
  if (!duration_error.empty()) return duration_error;
  if (!std::isfinite(raw_s) || raw_s < 0.0 ||
      raw_s > kMaxRawTimeS140)
    return detail::err140(
        "RawTimeOutOfRange",
        "raw_s=" + detail::num140(raw_s) + ":range=0.." +
            detail::num140(kMaxRawTimeS140));
  MappedTime140 made;
  made.raw_s = raw_s;
  switch (mode) {
    case LoopMode140::Once:
      made.effective_s = std::min(raw_s, duration_s);
      made.finished = raw_s >= duration_s;
      break;
    case LoopMode140::Loop: {
      const double cycles = std::floor(raw_s / duration_s);
      made.cycle = static_cast<std::uint64_t>(cycles);
      made.effective_s = raw_s - cycles * duration_s;
      // Guard the exact-multiple edge against
      // floating-point residue at the duration.
      if (made.effective_s >= duration_s) {
        made.effective_s -= duration_s;
        ++made.cycle;
      }
      if (made.effective_s < 0.0) made.effective_s = 0.0;
      break;
    }
    case LoopMode140::PingPong: {
      const double period = 2.0 * duration_s;
      const double cycles = std::floor(raw_s / period);
      made.cycle = static_cast<std::uint64_t>(cycles);
      const double phase = raw_s - cycles * period;
      if (phase <= duration_s) {
        made.effective_s = phase;
        made.direction = 1;
      } else {
        made.effective_s = period - phase;
        made.direction = -1;
      }
      if (made.effective_s < 0.0) made.effective_s = 0.0;
      if (made.effective_s > duration_s)
        made.effective_s = duration_s;
      break;
    }
  }
  *out = made;
  return "";
}

// ---- Timeline state ------------------------------

struct TimelineState140 {
  double duration_s = kDefaultDurationS140;
  double raw_time_s = 0.0;
  LoopMode140 loop_mode = LoopMode140::Loop;
  std::uint64_t seed = 1;
  bool playing = false;
  std::uint64_t revision = 0;
  std::uint64_t scrubs = 0;
  std::uint64_t seed_changes = 0;
  // Seed text editing buffer (UI only; excluded
  // from equality, like last_error/last_status).
  char seed_buffer[kSeedTextCapacity140] = "1";
  std::uint64_t seed_buffer_for = 1;
  std::string last_error;
  std::string last_status;
  bool operator==(const TimelineState140& other) const {
    return duration_s == other.duration_s &&
           raw_time_s == other.raw_time_s &&
           loop_mode == other.loop_mode &&
           seed == other.seed && playing == other.playing &&
           revision == other.revision &&
           scrubs == other.scrubs &&
           seed_changes == other.seed_changes;
  }
};

inline std::string validate_state140(
    const TimelineState140& state) {
  if (!loop_mode_valid140(state.loop_mode))
    return detail::err140(
        "LoopModeInvalid",
        "mode=" +
            std::to_string(static_cast<int>(state.loop_mode)));
  const std::string duration_error =
      validate_duration140(state.duration_s);
  if (!duration_error.empty()) return duration_error;
  if (!std::isfinite(state.raw_time_s) ||
      state.raw_time_s < 0.0 ||
      state.raw_time_s > kMaxRawTimeS140)
    return detail::err140(
        "RawTimeOutOfRange",
        "raw_s=" + detail::num140(state.raw_time_s) +
            ":range=0.." + detail::num140(kMaxRawTimeS140));
  return "";
}

inline MappedTime140 mapped140(
    const TimelineState140& state) {
  MappedTime140 mapped;
  // A validated state always maps; an invalid
  // state yields the zero mapping and sample140
  // refuses by name before using it.
  (void)map_time140(state.loop_mode, state.duration_s,
                    state.raw_time_s, &mapped);
  return mapped;
}

// ---- Transactional edits -------------------------
// Each edit validates a candidate whole; on a
// named refusal the live timeline is untouched.

namespace detail {
inline std::string commit140(TimelineState140* state,
                             TimelineState140 candidate,
                             const char* op) {
  if (state == nullptr)
    return err140("NullTarget", op);
  const std::string error = validate_state140(candidate);
  if (!error.empty()) return error;
  // Preserve UI-only fields across the commit.
  std::memcpy(candidate.seed_buffer, state->seed_buffer,
              sizeof(candidate.seed_buffer));
  candidate.seed_buffer_for = state->seed_buffer_for;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
}  // namespace detail

inline std::string set_duration140(TimelineState140* state,
                                   double duration_s) {
  if (state == nullptr)
    return detail::err140("NullTarget", "set_duration");
  if (duration_s == state->duration_s) return "";
  TimelineState140 candidate = *state;
  candidate.duration_s = duration_s;
  ++candidate.revision;
  // Raw time is kept as-is: the mapping clamps
  // (once) or wraps/reflects (loop/pingpong), so
  // shrinking the duration never silently moves
  // the playhead.
  return detail::commit140(state, std::move(candidate),
                           "set_duration");
}

inline std::string set_loop_mode140(TimelineState140* state,
                                    LoopMode140 mode) {
  if (state == nullptr)
    return detail::err140("NullTarget", "set_loop_mode");
  if (!loop_mode_valid140(mode))
    return detail::err140(
        "LoopModeInvalid",
        "mode=" + std::to_string(static_cast<int>(mode)));
  if (mode == state->loop_mode) return "";
  TimelineState140 candidate = *state;
  candidate.loop_mode = mode;
  ++candidate.revision;
  return detail::commit140(state, std::move(candidate),
                           "set_loop_mode");
}

inline std::string parse_loop_mode140(const std::string& text,
                                     LoopMode140* out) {
  if (out == nullptr)
    return detail::err140("NullTarget", "parse_loop_mode");
  if (text == "once") {
    *out = LoopMode140::Once;
    return "";
  }
  if (text == "loop") {
    *out = LoopMode140::Loop;
    return "";
  }
  if (text == "pingpong") {
    *out = LoopMode140::PingPong;
    return "";
  }
  return detail::err140("LoopModeUnknown", "text=" + text);
}

inline std::string set_seed140(TimelineState140* state,
                               std::uint64_t seed) {
  if (state == nullptr)
    return detail::err140("NullTarget", "set_seed");
  if (seed == state->seed) return "";
  TimelineState140 candidate = *state;
  candidate.seed = seed;
  ++candidate.seed_changes;
  ++candidate.revision;
  return detail::commit140(state, std::move(candidate),
                           "set_seed");
}

// Strict seed text: decimal digits, or 0x/0X
// followed by hex digits. No sign, no spaces,
// no suffix. Overflow refuses by name.
inline std::string parse_seed140(const std::string& text,
                                 std::uint64_t* out) {
  if (out == nullptr)
    return detail::err140("NullTarget", "parse_seed");
  if (text.empty())
    return detail::err140("SeedTextEmpty", "parse_seed");
  std::size_t at = 0;
  unsigned base = 10;
  if (text.size() > 2 && text[0] == '0' &&
      (text[1] == 'x' || text[1] == 'X')) {
    base = 16;
    at = 2;
  }
  std::uint64_t value = 0;
  for (; at < text.size(); ++at) {
    const char ch = text[at];
    unsigned digit = 0;
    if (ch >= '0' && ch <= '9')
      digit = static_cast<unsigned>(ch - '0');
    else if (base == 16 && ch >= 'a' && ch <= 'f')
      digit = static_cast<unsigned>(ch - 'a') + 10u;
    else if (base == 16 && ch >= 'A' && ch <= 'F')
      digit = static_cast<unsigned>(ch - 'A') + 10u;
    else
      return detail::err140("SeedTextInvalid",
                            "text=" + text);
    if (value > (UINT64_MAX - digit) / base)
      return detail::err140("SeedTextOverflow",
                            "text=" + text);
    value = value * base + digit;
  }
  *out = value;
  return "";
}

inline std::string set_seed_text140(TimelineState140* state,
                                    const std::string& text) {
  if (state == nullptr)
    return detail::err140("NullTarget", "set_seed_text");
  std::uint64_t seed = 0;
  const std::string error = parse_seed140(text, &seed);
  if (!error.empty()) return error;
  return set_seed140(state, seed);
}

// Deterministic next seed (splitmix64 of the
// current seed); never rand(), never wall clock.
inline std::string next_seed140(TimelineState140* state) {
  if (state == nullptr)
    return detail::err140("NullTarget", "next_seed");
  std::uint64_t seed = par::splitmix64(
      state->seed ^ 0x1401401401401401ULL);
  if (seed == state->seed) seed = state->seed + 1;
  return set_seed140(state, seed);
}

// Scrub the playhead inside one duration. The
// preview is re-simulated from scratch at the
// mapped time by sample140; scrubbing itself
// accumulates nothing.
inline std::string scrub_to140(TimelineState140* state,
                               double time_s) {
  if (state == nullptr)
    return detail::err140("NullTarget", "scrub_to");
  const std::string state_error = validate_state140(*state);
  if (!state_error.empty()) return state_error;
  if (!std::isfinite(time_s) || time_s < 0.0 ||
      time_s > state->duration_s)
    return detail::err140(
        "ScrubOutOfRange",
        "time_s=" + detail::num140(time_s) + ":range=0.." +
            detail::num140(state->duration_s));
  TimelineState140 candidate = *state;
  candidate.raw_time_s = time_s;
  ++candidate.scrubs;
  ++candidate.revision;
  return detail::commit140(state, std::move(candidate),
                           "scrub_to");
}

inline std::string scrub_fraction140(TimelineState140* state,
                                     double fraction) {
  if (state == nullptr)
    return detail::err140("NullTarget", "scrub_fraction");
  if (!std::isfinite(fraction) || fraction < 0.0 ||
      fraction > 1.0)
    return detail::err140(
        "ScrubFractionOutOfRange",
        "fraction=" + detail::num140(fraction) +
            ":range=0..1");
  return scrub_to140(state, fraction * state->duration_s);
}

inline std::string restart140(TimelineState140* state) {
  if (state == nullptr)
    return detail::err140("NullTarget", "restart");
  TimelineState140 candidate = *state;
  candidate.raw_time_s = 0.0;
  ++candidate.revision;
  return detail::commit140(state, std::move(candidate),
                           "restart");
}

// Pressing play on a finished once timeline
// restarts it from zero (disclosed, standard
// transport behaviour); other modes resume.
inline std::string set_playing140(TimelineState140* state,
                                  bool playing) {
  if (state == nullptr)
    return detail::err140("NullTarget", "set_playing");
  TimelineState140 candidate = *state;
  if (playing && candidate.loop_mode == LoopMode140::Once &&
      candidate.raw_time_s >= candidate.duration_s)
    candidate.raw_time_s = 0.0;
  candidate.playing = playing;
  ++candidate.revision;
  return detail::commit140(state, std::move(candidate),
                           "set_playing");
}

// Caller-driven playback advance. Paused ticks
// are a no-op success. Once clamps at the
// duration and clears playing; loop/pingpong
// fold whole periods so raw time stays bounded
// while the mapped sample is preserved exactly.
inline std::string tick140(TimelineState140* state,
                           double dt_s) {
  if (state == nullptr)
    return detail::err140("NullTarget", "tick");
  const std::string state_error = validate_state140(*state);
  if (!state_error.empty()) return state_error;
  if (!std::isfinite(dt_s) || dt_s < 0.0 ||
      dt_s > kMaxTickDtS140)
    return detail::err140(
        "TickDtOutOfRange",
        "dt_s=" + detail::num140(dt_s) + ":range=0.." +
            detail::num140(kMaxTickDtS140));
  if (!state->playing || dt_s == 0.0) return "";
  TimelineState140 candidate = *state;
  candidate.raw_time_s += dt_s;
  switch (candidate.loop_mode) {
    case LoopMode140::Once:
      if (candidate.raw_time_s >= candidate.duration_s) {
        candidate.raw_time_s = candidate.duration_s;
        candidate.playing = false;
      }
      break;
    case LoopMode140::Loop:
      if (candidate.raw_time_s > kMaxRawTimeS140)
        candidate.raw_time_s =
            std::fmod(candidate.raw_time_s,
                      candidate.duration_s);
      break;
    case LoopMode140::PingPong:
      if (candidate.raw_time_s > kMaxRawTimeS140)
        candidate.raw_time_s =
            std::fmod(candidate.raw_time_s,
                      2.0 * candidate.duration_s);
      break;
  }
  ++candidate.revision;
  return detail::commit140(state, std::move(candidate),
                           "tick");
}

// ---- Deterministic sample + state hash -----------

inline std::uint64_t state_hash140(
    const par::EmitterParams& params, std::uint64_t seed,
    double effective_s, const par::PreviewFrame& frame) {
  std::uint64_t hash = 1469598103934665603ULL;
  hash = detail::mix140(hash, seed);
  hash = detail::mix140(
      hash, detail::double_bits140(effective_s));
  hash = detail::mix140(
      hash, detail::double_bits140(params.emission_rate));
  hash = detail::mix140(
      hash, detail::double_bits140(params.lifetime_s));
  hash = detail::mix140(hash,
                        detail::double_bits140(params.speed));
  hash = detail::mix140(
      hash, detail::double_bits140(params.speed_variance));
  hash = detail::mix140(
      hash, detail::double_bits140(params.size_start));
  hash = detail::mix140(
      hash, detail::double_bits140(params.size_end));
  hash = detail::mix140(
      hash, detail::double_bits140(params.gravity));
  hash = detail::mix140(
      hash, detail::double_bits140(params.spread_degrees));
  hash = detail::mix140(
      hash, static_cast<std::uint64_t>(
                params.color_curve.size()));
  for (const par::ColorKey& key : params.color_curve) {
    hash = detail::mix140(hash,
                          detail::double_bits140(key.t));
    hash = detail::mix140(hash,
                          detail::double_bits140(key.r));
    hash = detail::mix140(hash,
                          detail::double_bits140(key.g));
    hash = detail::mix140(hash,
                          detail::double_bits140(key.b));
    hash = detail::mix140(hash,
                          detail::double_bits140(key.a));
  }
  hash = detail::mix140(
      hash, static_cast<std::uint64_t>(
                frame.requested_count));
  hash = detail::mix140(
      hash,
      static_cast<std::uint64_t>(frame.particle_count));
  for (const par::PreviewParticle& particle :
       frame.particles) {
    hash = detail::mix140(
        hash, detail::double_bits140(particle.x));
    hash = detail::mix140(
        hash, detail::double_bits140(particle.y));
    hash = detail::mix140(
        hash, detail::double_bits140(particle.z));
    hash = detail::mix140(
        hash, detail::double_bits140(particle.age_s));
    hash = detail::mix140(
        hash, detail::double_bits140(particle.size));
    hash = detail::mix140(
        hash, detail::double_bits140(particle.color.r));
    hash = detail::mix140(
        hash, detail::double_bits140(particle.color.g));
    hash = detail::mix140(
        hash, detail::double_bits140(particle.color.b));
    hash = detail::mix140(
        hash, detail::double_bits140(particle.color.a));
  }
  // Final avalanche so single-field changes
  // spread across the whole hash.
  hash ^= hash >> 33;
  hash *= 0xff51afd7ed558ccdULL;
  hash ^= hash >> 33;
  return hash;
}

inline std::string hash_hex140(std::uint64_t hash) {
  char buffer[32];
  std::snprintf(buffer, sizeof(buffer), "%016llx",
                static_cast<unsigned long long>(hash));
  return buffer;
}

struct Sample140 {
  std::string error;
  MappedTime140 mapped;
  std::uint64_t seed = 0;
  std::uint64_t state_hash = 0;
  std::string hash_hex;
  par::PreviewFrame frame;
  bool ok() const { return error.empty(); }
};

// Re-simulate the preview from scratch at the
// mapped effective time. Pure in (panel params,
// timeline state): same seed + same effective
// time always yields identical particles and
// hash. On a named refusal *out is untouched.
inline std::string sample140(const par::ParticlePanel* panel,
                             const TimelineState140& state,
                             Sample140* out) {
  if (out == nullptr)
    return detail::err140("NullTarget", "sample");
  if (panel == nullptr)
    return detail::err140("NullTarget", "sample_panel");
  const std::string state_error = validate_state140(state);
  if (!state_error.empty()) return state_error;
  Sample140 made;
  const std::string map_error =
      map_time140(state.loop_mode, state.duration_s,
                  state.raw_time_s, &made.mapped);
  if (!map_error.empty()) return map_error;
  made.seed = state.seed;
  made.frame = panel->preview_frame(
      made.mapped.effective_s, state.seed);
  if (!made.frame.ok()) return made.frame.error;
  made.state_hash = state_hash140(
      panel->params(), state.seed,
      made.mapped.effective_s, made.frame);
  made.hash_hex = hash_hex140(made.state_hash);
  *out = std::move(made);
  return "";
}

// The software preview must never be presented
// as a real GPU result; refused unconditionally.
inline std::string claim_real_gpu140() {
  return detail::err140(
      "RealGpuClaimRefused",
      "preview=software_preview:real_gpu=NOT_VERIFIED");
}

inline std::string describe140(const TimelineState140& state,
                               const Sample140* sample) {
  std::string text = "Particle140 mode=";
  text += loop_mode_name140(state.loop_mode);
  text += " duration_s=" + detail::num140(state.duration_s);
  text += " raw_s=" + detail::num140(state.raw_time_s);
  if (sample != nullptr) {
    text += " effective_s=" +
            detail::num140(sample->mapped.effective_s);
    text += " cycle=" +
            std::to_string(sample->mapped.cycle);
    text += sample->mapped.direction >= 0
                ? " direction=forward"
                : " direction=reverse";
    text += sample->mapped.finished ? " finished=yes"
                                     : " finished=no";
    text += " particles=" +
            std::to_string(sample->frame.particle_count);
    text += " hash=" + sample->hash_hex;
  }
  text += " seed=" + std::to_string(state.seed);
  text += state.playing ? " playing=yes" : " playing=no";
  text += " scrubs=" + std::to_string(state.scrubs);
  text += " seed_changes=" +
          std::to_string(state.seed_changes);
  text += " preview=software_preview";
  text += " persistence=NOT_DONE";
  text += " real_window=NOT_VERIFIED";
  text += " real_click=NOT_VERIFIED";
  text += " gpu=NOT_VERIFIED registry=68";
  return text;
}

// Nice timeline tick step for a duration: the
// smallest step keeping at most ~10 intervals.
inline double tick_step140(double duration_s) {
  constexpr double kSteps[] = {0.1, 0.25, 0.5, 1.0, 2.0,
                               5.0, 10.0, 15.0, 30.0};
  for (double step : kSteps)
    if (duration_s / step <= 10.0) return step;
  return 30.0;
}

// Keep the seed text buffer showing the live
// seed unless the user has typed divergent
// text into it (then their text stands until
// Apply). Returns true when it rewrote.
inline bool sync_seed_buffer140(TimelineState140* state) {
  if (state == nullptr) return false;
  if (state->seed == state->seed_buffer_for) return false;
  std::uint64_t shown = 0;
  const std::string error =
      parse_seed140(state->seed_buffer, &shown);
  if (!error.empty() || shown != state->seed_buffer_for)
    return false;  // user text in progress
  std::snprintf(state->seed_buffer,
                sizeof(state->seed_buffer), "%llu",
                static_cast<unsigned long long>(state->seed));
  state->seed_buffer_for = state->seed;
  return true;
}

// ---- Section render ------------------------------
// English copy matching the particle panel;
// drawn inside draw_particle_panel where the
// old transport row was, above the preview
// canvas. Controls edit the timeline through
// the transactional API; the returned sample
// is computed after the edits so the canvas
// and the readouts describe the same frame.

struct Probe140 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::string loop_mode;
  double raw_s = 0.0;
  double effective_s = 0.0;
  std::uint64_t cycle = 0;
  int direction = 1;
  bool finished = false;
  std::uint64_t seed = 0;
  std::uint64_t state_hash = 0;
  std::string hash_hex;
  std::size_t particle_count = 0;
  std::size_t requested_count = 0;
  bool count_clamped = false;
  std::size_t tick_marks = 0;
};

struct SectionResult140 {
  std::string error;
  bool sample_valid = false;
  Sample140 sample;
};

inline SectionResult140 render_section140(
    TimelineState140* state, const par::ParticlePanel* panel,
    Probe140* probe = nullptr) {
  SectionResult140 result;
  Probe140 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe140();
  if (state == nullptr || panel == nullptr) {
    result.error =
        detail::err140("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Preview timeline (scrub / loop / seed)";
  (void)sync_seed_buffer140(state);

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Preview timeline (scrub / loop / seed)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(deterministic re-simulation; "
      "software_preview; real window NOT_VERIFIED)");

  // Transport row.
  if (ImGui::Button(state->playing ? "Pause" : "Play")) {
    const std::string error =
        set_playing140(state, !state->playing);
    state->last_error = error;
    if (error.empty())
      state->last_status =
          state->playing ? "playing" : "paused";
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Restart")) {
    const std::string error = restart140(state);
    state->last_error = error;
    if (error.empty()) state->last_status = "restarted";
  }
  ImGui::SameLine();
  ImGui::SetNextItemWidth(150.0f);
  if (ImGui::BeginCombo("Loop mode",
                        loop_mode_name140(state->loop_mode))) {
    constexpr LoopMode140 kModes[] = {LoopMode140::Once,
                                      LoopMode140::Loop,
                                      LoopMode140::PingPong};
    for (LoopMode140 mode : kModes) {
      if (ImGui::Selectable(loop_mode_name140(mode),
                            state->loop_mode == mode)) {
        const std::string error =
            set_loop_mode140(state, mode);
        state->last_error = error;
        if (error.empty())
          state->last_status =
              std::string("loop mode ") +
              loop_mode_name140(mode);
      }
    }
    ImGui::EndCombo();
  }
  ImGui::SameLine();
  float duration = static_cast<float>(state->duration_s);
  ImGui::SetNextItemWidth(170.0f);
  if (ImGui::SliderFloat(
          "Duration (s)", &duration,
          static_cast<float>(kMinDurationS140),
          static_cast<float>(kMaxDurationS140), "%.2f")) {
    const std::string error =
        set_duration140(state, static_cast<double>(duration));
    if (!error.empty()) state->last_error = error;
  }

  // Seed row: strict text apply plus steppers.
  ImGui::SetNextItemWidth(190.0f);
  ImGui::InputText("Seed", state->seed_buffer,
                   sizeof(state->seed_buffer));
  ImGui::SameLine();
  if (ImGui::SmallButton("Apply seed")) {
    const std::string error =
        set_seed_text140(state, state->seed_buffer);
    state->last_error = error;
    if (error.empty()) {
      state->seed_buffer_for = state->seed;
      state->last_status =
          "seed " + std::to_string(state->seed) + " applied";
    }
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Seed -1")) {
    const std::string error =
        set_seed140(state, state->seed - 1);
    state->last_error = error;
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Seed +1")) {
    const std::string error =
        set_seed140(state, state->seed + 1);
    state->last_error = error;
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Next seed")) {
    const std::string error = next_seed140(state);
    state->last_error = error;
    if (error.empty())
      state->last_status =
          "seed " + std::to_string(state->seed);
  }
  ImGui::SameLine();
  ImGui::TextDisabled("seed %llu (same seed + same time = "
                      "same frame)",
                      static_cast<unsigned long long>(
                          state->seed));

  // Timeline bar: click or drag scrubs through
  // scrub_fraction140; the playhead shows the
  // mapped effective position.
  const float bar_height = 56.0f;
  const ImVec2 bar_origin = ImGui::GetCursorScreenPos();
  const float bar_width = ImGui::GetContentRegionAvail().x;
  if (bar_width > 40.0f) {
    ImGui::InvisibleButton("##particle140_timeline",
                           ImVec2(bar_width, bar_height));
    if (ImGui::IsItemActive()) {
      const ImVec2 mouse = ImGui::GetMousePos();
      const double fraction = std::clamp(
          static_cast<double>(mouse.x - bar_origin.x) /
              static_cast<double>(bar_width),
          0.0, 1.0);
      const std::string error =
          scrub_fraction140(state, fraction);
      if (!error.empty())
        state->last_error = error;
      else
        state->last_error.clear();
    }
    const MappedTime140 mapped = mapped140(*state);
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImVec2 bar_end(bar_origin.x + bar_width,
                         bar_origin.y + bar_height);
    draw->AddRectFilled(bar_origin, bar_end,
                        IM_COL32(24, 27, 34, 255));
    const float track_y = bar_origin.y + 22.0f;
    const float played = bar_width *
                         static_cast<float>(
                             state->duration_s > 0.0
                                 ? mapped.effective_s /
                                       state->duration_s
                                 : 0.0);
    draw->AddRectFilled(
        ImVec2(bar_origin.x, track_y - 5.0f),
        ImVec2(bar_origin.x + bar_width, track_y + 5.0f),
        IM_COL32(52, 58, 70, 255));
    draw->AddRectFilled(
        ImVec2(bar_origin.x, track_y - 5.0f),
        ImVec2(bar_origin.x + played, track_y + 5.0f),
        IM_COL32(255, 190, 70, 255));
    const double step = tick_step140(state->duration_s);
    for (double tick = 0.0; tick <= state->duration_s + 1e-9;
         tick += step) {
      const float x = bar_origin.x +
                      bar_width * static_cast<float>(
                                      tick /
                                      state->duration_s);
      draw->AddLine(ImVec2(x, track_y - 9.0f),
                    ImVec2(x, track_y + 9.0f),
                    IM_COL32(140, 148, 164, 255), 1.0f);
      char label[32];
      std::snprintf(label, sizeof(label), "%.4g", tick);
      draw->AddText(ImVec2(x - 8.0f, track_y + 12.0f),
                    IM_COL32(180, 188, 200, 255), label);
      ++probe->tick_marks;
    }
    const float head_x = bar_origin.x + played;
    draw->AddLine(ImVec2(head_x, bar_origin.y + 4.0f),
                  ImVec2(head_x, bar_end.y - 16.0f),
                  IM_COL32(120, 220, 255, 255), 2.0f);
    draw->AddCircleFilled(ImVec2(head_x, track_y), 6.0f,
                          IM_COL32(240, 248, 255, 255));
    draw->AddCircle(ImVec2(head_x, track_y), 6.0f,
                    IM_COL32(20, 24, 32, 255), 0, 1.5f);
    char head_label[160];
    std::snprintf(
        head_label, sizeof(head_label),
        "%s raw %.3fs -> effective %.3fs cycle %llu %s%s",
        loop_mode_name140(state->loop_mode), mapped.raw_s,
        mapped.effective_s,
        static_cast<unsigned long long>(mapped.cycle),
        mapped.direction >= 0 ? "forward" : "reverse",
        mapped.finished ? " finished" : "");
    draw->AddText(ImVec2(bar_origin.x + 6.0f,
                         bar_origin.y + 3.0f),
                  IM_COL32(240, 242, 248, 255), head_label);
  }

  // Numeric scrub (the deterministic path). The
  // slider shows the effective position;
  // dragging it scrubs the playhead there and
  // resets the cycle, disclosed in the label.
  const MappedTime140 mapped_now = mapped140(*state);
  float scrub = static_cast<float>(mapped_now.effective_s);
  ImGui::SetNextItemWidth(260.0f);
  if (ImGui::SliderFloat(
          "Scrub (s)", &scrub, 0.0f,
          static_cast<float>(state->duration_s), "%.3f")) {
    const std::string error =
        scrub_to140(state, static_cast<double>(scrub));
    if (!error.empty()) state->last_error = error;
  }
  ImGui::SameLine();
  ImGui::TextDisabled(
      "drag the timeline or scrub; re-simulated "
      "from scratch, cycle resets on scrub");

  // Post-edit sample: readouts and the panel
  // canvas describe this exact frame.
  Sample140 sample;
  const std::string sample_error =
      sample140(panel, *state, &sample);
  result.sample_valid = sample_error.empty();
  if (result.sample_valid) {
    probe->loop_mode = loop_mode_name140(state->loop_mode);
    probe->raw_s = sample.mapped.raw_s;
    probe->effective_s = sample.mapped.effective_s;
    probe->cycle = sample.mapped.cycle;
    probe->direction = sample.mapped.direction;
    probe->finished = sample.mapped.finished;
    probe->seed = sample.seed;
    probe->state_hash = sample.state_hash;
    probe->hash_hex = sample.hash_hex;
    probe->particle_count = sample.frame.particle_count;
    probe->requested_count = sample.frame.requested_count;
    probe->count_clamped = sample.frame.count_clamped;
    ImGui::TextDisabled(
        "%s: %zu particles (requested %zu%s), seed %llu, "
        "hash %s; real GPU NOT_VERIFIED",
        sample.frame.label.c_str(),
        sample.frame.particle_count,
        sample.frame.requested_count,
        sample.frame.count_clamped ? ", clamped to cap" : "",
        static_cast<unsigned long long>(sample.seed),
        sample.hash_hex.c_str());
    result.sample = std::move(sample);
  } else {
    result.error = sample_error;
    ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f),
                       "%s", sample_error.c_str());
  }
  ImGui::PushTextWrapPos(0.0f);
  if (!state->last_status.empty())
    ImGui::TextDisabled("%s", state->last_status.c_str());
  if (!state->last_error.empty())
    ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f),
                       "%s", state->last_error.c_str());
  probe->footer = describe140(
      *state, result.sample_valid ? &result.sample : nullptr);
  ImGui::TextDisabled("%s", probe->footer.c_str());
  ImGui::PopTextWrapPos();
  return result;
}

}  // namespace wf::editor::particle140
