// Shuttleforge M8-M11 advance, tenth cut (2026-12-25
// late, based on advance9). Data-layer pieces only:
//
//  M9+: VbvProfile -- strict-VBV encode profile with a
//      proved sliding-window bound. VBV bucket model:
//      the decoder buffer holds at most bufsize bits and
//      drains/refills at maxrate; in any interval of
//      length T the encoder can emit at most the bits
//      already in the bucket plus what refills during
//      the interval, i.e. bits(T) <= bufsize + maxrate*T.
//      For T = 1s the sliding 1s window is therefore
//      bounded by maxrate + bufsize, and a profile is
//      only accepted when that bound fits the window
//      cap. The old capture-chain profile (avg 2M,
//      maxrate 3M, bufsize 800k) bounds at 3.8Mbps and
//      measured 3.207Mbps worst window at 640x360
//      (ninth-cut red, kept in the advance9 report); the
//      new default (avg 2M, maxrate 2.4M, bufsize 600k)
//      bounds at exactly the 3.0Mbps cap and measured
//      2.553Mbps worst window, avg spend 1.715Mbps
//      (97% of old), PSNR 56.24dB vs source frames (old
//      56.57dB). Bucket depth beat peak rate: the
//      2.7M/300k alternative spent only 1.502Mbps at
//      55.62dB on the same frames. tools/
//      m9_capture_chain.sh carries the same defaults via
//      M9_MAXRATE/M9_BUFSIZE env. No hardware encode;
//      real GPU NOT_VERIFIED.
//
//  M10+: PresentPacing -- vsync-grid presentation model
//      over the advance8 SequencerClock schedule.
//      Frames become ready at submit+render time and are
//      quantized up to the next vsync slot (refresh_hz
//      parameter). Late-frame policy is named:
//      DROP_LATE (latest-wins: at each vsync present
//      the newest ready frame, skipped frames are
//      named-dropped) or REPEAT_PREVIOUS (in-order,
//      never drop: a vsync with no new ready frame
//      repeats the previous frame, late frames shift).
//      Render time over the frame budget (default one
//      vsync period) is flagged per frame, never
//      clamped. A scripted render-time sequence replays
//      to a deterministic hash; changing refresh rate,
//      policy or render times changes the hash. No real
//      vsync, no GPU presentation (NOT_VERIFIED beyond
//      this model); the caller supplies render times.
//
//  AICL+: batch package loading over aicl_package.h
//      topological order. Scripts load package by
//      package (dependencies first), manifest order
//      inside a package, through an injected loader
//      (tests inject fakes; the real path adapts
//      AiclHotReloader per script file -- see the test
//      TU for the adapter, kept out of this header so
//      the data layer does not drag in the runtime).
//      One bad script is isolated: independent scripts
//      continue, downstream scripts (explicit script
//      edges, or any script of a package depending on a
//      package with a failed/skipped script) are
//      named-skipped DEPENDENCY_FAILED, never pretended
//      loaded. Rollback policy is a named enum:
//      KEEP_GOOD keeps successes, ALL_OR_NOTHING rolls
//      every batch-loaded script back in reverse order
//      through the loader's unload hook (refused by
//      name up front when no unload hook is given --
//      rollback is never faked). The loader must report
//      the SHA-256 of the bytes it loaded; a mismatch
//      against the manifest lock is a named failure.
//      A3 online channel untouched: nothing here can
//      widen it, scripts still run offline by default
//      through the hot reloader's policy.
//
//  M11+: AssetImportPipeline -- glTF import task ->
//      advance9 FormalAssetGate (licence gate) -> LOD
//      generation job queue, as a data layer. Task and
//      job state machines are named (QUEUED / RUNNING /
//      DONE / FAILED + named reason), queue order is
//      deterministic (priority desc, enqueue sequence
//      asc), a candidate that fails the licence gate
//      never enters the LOD queue, synthetic candidates
//      are refused by the gate by name
//      (SYNTHETIC_NOT_FORMAL), and LOD generation itself
//      is a caller-supplied executor (missing executor
//      is a named refusal, the job stays QUEUED -- no
//      fake LOD output is fabricated). Nothing here is
//      or fabricates a formal asset;
//      formal_assets_present stays 0 for the Diamond
//      Beach requirement list.
//
// CPU software layer only. Real GPU / vsync / hardware
// encode NOT_VERIFIED; carrier 0/4, template 0/7,
// READY NONE, formal_assets=0, M7 gate untouched.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/framework/aicl_package.h"
#include "weftforge/render/m8_m11_advance9.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Strict-VBV profile + sliding-window bound validation.
struct VbvProfile {
  std::int64_t bitrate_bps = 2'000'000;   // average target
  std::int64_t maxrate_bps = 2'400'000;   // VBV drain rate
  std::int64_t bufsize_bits = 600'000;    // VBV bucket size
  double fps = 24.0;
  // Sliding 1s window cap. 0 means "the cap is maxrate
  // itself" (the historical gate reading: window must
  // not exceed the stated maxrate). Note that reading
  // makes any bufsize > 0 exceed the cap by the bucket
  // bound, which is exactly why the tenth-cut default
  // states its 3.0Mbps cap explicitly and lowers
  // maxrate under it instead of pretending maxrate
  // alone bounds the window.
  std::int64_t window_cap_bps = 3'000'000;
};

struct VbvValidation {
  std::string error;  // "" when the profile is accepted
  std::int64_t window_bound_bps = 0;  // maxrate + bufsize
  std::int64_t window_cap_bps = 0;    // effective cap
  std::int64_t headroom_bps = 0;      // cap - bound
  // Largest bufsize that would fit this maxrate under
  // the cap (cap - maxrate; <= 0 means maxrate alone
  // already meets/exceeds the cap and must come down).
  std::int64_t suggested_max_bufsize_bits = 0;
  // Largest maxrate that would fit this bufsize under
  // the cap (cap - bufsize).
  std::int64_t suggested_max_maxrate_bps = 0;
  double bufsize_seconds = 0.0;     // bufsize / maxrate
  double peak_to_average = 0.0;     // maxrate / bitrate
  double avg_frame_bits = 0.0;      // bitrate / fps
  bool ok() const { return error.empty(); }
};

// Validate one profile. Every refusal is named; nothing
// is silently clamped or repaired. The bound check is
// the bucket derivation in the header comment:
// bits in any 1s window <= bufsize + maxrate * 1s.
inline VbvValidation validate_vbv_profile(
    const VbvProfile& p) {
  VbvValidation out;
  out.window_cap_bps =
      p.window_cap_bps > 0 ? p.window_cap_bps : p.maxrate_bps;
  out.window_bound_bps = p.maxrate_bps + p.bufsize_bits;
  out.headroom_bps = out.window_cap_bps - out.window_bound_bps;
  out.suggested_max_bufsize_bits =
      out.window_cap_bps - p.maxrate_bps;
  out.suggested_max_maxrate_bps =
      out.window_cap_bps - p.bufsize_bits;
  if (p.bitrate_bps <= 0) {
    out.error = "VBV_BITRATE_INVALID";
    return out;
  }
  if (p.maxrate_bps <= 0) {
    out.error = "VBV_MAXRATE_INVALID";
    return out;
  }
  if (p.bufsize_bits <= 0) {
    out.error = "VBV_BUFSIZE_INVALID";
    return out;
  }
  if (!std::isfinite(p.fps) || p.fps <= 0.0) {
    out.error = "VBV_FPS_INVALID";
    return out;
  }
  if (p.window_cap_bps < 0) {
    out.error = "VBV_WINDOW_CAP_INVALID";
    return out;
  }
  if (p.maxrate_bps < p.bitrate_bps) {
    // A VBV drain rate below the average target cannot
    // sustain the target; x264 would silently undershoot.
    out.error = "VBV_MAXRATE_BELOW_BITRATE";
    return out;
  }
  out.bufsize_seconds = static_cast<double>(p.bufsize_bits) /
                        static_cast<double>(p.maxrate_bps);
  out.peak_to_average = static_cast<double>(p.maxrate_bps) /
                        static_cast<double>(p.bitrate_bps);
  out.avg_frame_bits = static_cast<double>(p.bitrate_bps) / p.fps;
  if (out.window_bound_bps > out.window_cap_bps) {
    out.error =
        "VBV_WINDOW_BOUND_EXCEEDS_CAP:bound=" +
        std::to_string(out.window_bound_bps) +
        ":cap=" + std::to_string(out.window_cap_bps) +
        ":suggested_bufsize_max=" +
        std::to_string(out.suggested_max_bufsize_bits) +
        ":suggested_maxrate_max=" +
        std::to_string(out.suggested_max_maxrate_bps);
    return out;
  }
  return out;
}

// The pre-tenth-cut capture-chain profile, kept as data
// so tests pin its rejection (bound 3.8Mbps > 3.0 cap).
inline VbvProfile vbv_profile_legacy_capture() {
  VbvProfile p;
  p.bitrate_bps = 2'000'000;
  p.maxrate_bps = 3'000'000;
  p.bufsize_bits = 800'000;
  p.fps = 24.0;
  p.window_cap_bps = 3'000'000;
  return p;
}
// Tenth-cut default (see header comment for the
// measured 2.4M/600k vs 2.7M/300k comparison).
inline VbvProfile vbv_profile_capture_default() {
  return VbvProfile{};
}

// ============================ M10+ ==========================
// Vsync-grid presentation pacing model.
enum class PresentLatePolicy {
  DropLate,        // latest-wins; skipped frames dropped
  RepeatPrevious,  // in-order; vsync repeats previous
};
inline const char* present_late_policy_name(
    PresentLatePolicy p) {
  switch (p) {
    case PresentLatePolicy::DropLate: return "DROP_LATE";
    case PresentLatePolicy::RepeatPrevious:
      return "REPEAT_PREVIOUS";
  }
  return "?";
}
enum class PresentSlotDecision {
  Present,         // a new frame is shown at this vsync
  RepeatPrevious,  // previous frame held for this vsync
};
inline const char* present_slot_decision_name(
    PresentSlotDecision d) {
  switch (d) {
    case PresentSlotDecision::Present: return "PRESENT";
    case PresentSlotDecision::RepeatPrevious:
      return "REPEAT_PREVIOUS";
  }
  return "?";
}

struct PresentPacingConfig {
  double refresh_hz = 60.0;    // vsync grid rate
  double content_fps = 24.0;   // sequencer frame rate
  PresentLatePolicy policy = PresentLatePolicy::DropLate;
  // Render budget per frame; 0 = one vsync period.
  // Exceeding it flags the frame over-budget (named in
  // the result), it does not by itself drop the frame:
  // the late policy decides presentation.
  double frame_budget_s = 0.0;
};

// One frame's render timing. ready = submit + render.
struct PresentFrameTiming {
  std::int64_t frame_index = 0;
  double submit_time_s = 0.0;
  double render_time_s = 0.0;
};
struct PresentSlot {
  std::int64_t vsync_index = 0;
  double present_time_s = 0.0;  // vsync_index / refresh_hz
  std::int64_t frame_index = -1;  // frame shown
  PresentSlotDecision decision =
      PresentSlotDecision::Present;
};
struct PresentFrameOutcome {
  std::int64_t frame_index = 0;
  bool presented = false;
  bool dropped_late = false;  // DROP_LATE policy only
  bool over_budget = false;   // render > frame budget
  std::int64_t present_vsync = -1;  // slot shown, if any
  double ready_time_s = 0.0;
  // ready_time quantized up to the vsync grid.
  std::int64_t ready_vsync = -1;
};
struct PresentPacingResult {
  std::string error;
  std::vector<PresentSlot> slots;  // one per vsync shown
  std::vector<PresentFrameOutcome> frames;  // input order
  std::int64_t presented_count = 0;
  std::int64_t dropped_count = 0;
  std::int64_t repeat_count = 0;
  std::int64_t over_budget_count = 0;
  std::uint64_t hash = 0;  // deterministic sequence hash
  bool ok() const { return error.empty(); }
};

class PresentPacer {
 public:
  explicit PresentPacer(PresentPacingConfig config = {})
      : config_(config) {
    if (!std::isfinite(config_.refresh_hz) ||
        config_.refresh_hz <= 0.0) {
      error_ = "PRESENT_PACING_REFRESH_INVALID";
      return;
    }
    if (!std::isfinite(config_.content_fps) ||
        config_.content_fps <= 0.0) {
      error_ = "PRESENT_PACING_CONTENT_FPS_INVALID";
      return;
    }
    if (config_.policy != PresentLatePolicy::DropLate &&
        config_.policy != PresentLatePolicy::RepeatPrevious) {
      error_ = "PRESENT_PACING_POLICY_INVALID";
      return;
    }
    if (!std::isfinite(config_.frame_budget_s) ||
        config_.frame_budget_s < 0.0) {
      error_ = "PRESENT_PACING_BUDGET_INVALID";
      return;
    }
  }

  bool ok() const { return error_.empty(); }
  const std::string& error() const { return error_; }
  const PresentPacingConfig& config() const { return config_; }
  double vsync_period_s() const {
    return 1.0 / config_.refresh_hz;
  }
  double frame_budget_s() const {
    return config_.frame_budget_s > 0.0
               ? config_.frame_budget_s
               : vsync_period_s();
  }

  // Quantize a ready time up to the vsync grid: the
  // first vsync at or after t. Negative / non-finite /
  // absurd times are named refusals (-1 + error set),
  // never clamped onto the grid.
  std::int64_t quantize_to_vsync(double t_s,
                                 std::string* error_out) const {
    auto fail = [error_out](const char* e) {
      if (error_out) *error_out = e;
      return std::int64_t{-1};
    };
    if (!ok()) return fail(error_.c_str());
    if (!std::isfinite(t_s)) return fail("PRESENT_TIME_NON_FINITE");
    if (t_s < 0.0) return fail("PRESENT_TIME_NEGATIVE");
    const double slots = t_s * config_.refresh_hz;
    if (slots > 9.0e15) return fail("PRESENT_TIME_TOO_LARGE");
    if (error_out) *error_out = "";
    // Epsilon keeps an exactly-on-grid time on its own
    // vsync despite binary rounding (e.g. 5/60 * 60).
    return static_cast<std::int64_t>(std::ceil(slots - 1e-9));
  }
  double vsync_time_s(std::int64_t vsync_index) const {
    return static_cast<double>(vsync_index) /
           config_.refresh_hz;
  }

  // Simulate presentation of frames with explicit
  // timings (frame_index strictly increasing). Slots
  // run from the first frame's ready vsync until the
  // last frame is presented (DROP_LATE: or dropped in
  // favour of a newer frame). Deterministic: same
  // config + timings -> same slots, outcomes and hash.
  PresentPacingResult simulate(
      const std::vector<PresentFrameTiming>& timings) const {
    PresentPacingResult out;
    if (!ok()) {
      out.error = error_;
      return out;
    }
    if (timings.empty()) {
      out.error = "PRESENT_PACING_NO_FRAMES";
      return out;
    }
    const double budget = frame_budget_s();
    out.frames.reserve(timings.size());
    for (std::size_t i = 0; i < timings.size(); ++i) {
      const PresentFrameTiming& t = timings[i];
      if (i > 0 && t.frame_index <= timings[i - 1].frame_index) {
        out.error = "PRESENT_PACING_FRAME_ORDER_INVALID:" +
                    std::to_string(t.frame_index);
        return out;
      }
      if (!std::isfinite(t.submit_time_s) ||
          t.submit_time_s < 0.0) {
        out.error = "PRESENT_PACING_SUBMIT_TIME_INVALID:" +
                    std::to_string(t.frame_index);
        return out;
      }
      if (!std::isfinite(t.render_time_s) ||
          t.render_time_s < 0.0) {
        out.error = "PRESENT_PACING_RENDER_TIME_INVALID:" +
                    std::to_string(t.frame_index);
        return out;
      }
      PresentFrameOutcome fo;
      fo.frame_index = t.frame_index;
      fo.ready_time_s = t.submit_time_s + t.render_time_s;
      fo.over_budget = t.render_time_s > budget;
      if (fo.over_budget) ++out.over_budget_count;
      std::string qerr;
      fo.ready_vsync = quantize_to_vsync(fo.ready_time_s, &qerr);
      if (!qerr.empty()) {
        out.error = qerr + ":" + std::to_string(t.frame_index);
        return out;
      }
      out.frames.push_back(fo);
    }

    // Slot simulation. Guard: a pathological ready time
    // far in the future would spin repeats forever, so
    // the slot span is capped and named, not truncated.
    const std::int64_t first_slot = out.frames.front().ready_vsync;
    const std::int64_t last_ready = out.frames.back().ready_vsync;
    constexpr std::int64_t kMaxSlots = 10'000'000;
    if (last_ready - first_slot > kMaxSlots) {
      out.error = "PRESENT_PACING_SLOT_LIMIT";
      return out;
    }
    std::size_t next = 0;  // next unpresented frame index
    std::int64_t last_shown = -1;
    for (std::int64_t slot = first_slot;; ++slot) {
      if (slot - first_slot > kMaxSlots +
                                    static_cast<std::int64_t>(
                                        timings.size())) {
        out.error = "PRESENT_PACING_SLOT_LIMIT";
        return out;
      }
      // Ready frames at or before this vsync. Ready
      // times need not be monotonic in frame order (a
      // newer frame can finish rendering first), so
      // DROP_LATE scans all unpresented frames;
      // REPEAT_PREVIOUS only ever considers the next
      // frame in order.
      bool have_pick = false;
      std::size_t pick = next;
      if (config_.policy == PresentLatePolicy::DropLate) {
        for (std::size_t i = next; i < out.frames.size();
             ++i) {
          if (out.frames[i].ready_vsync <= slot) {
            pick = i;  // newest ready frame wins
            have_pick = true;
          }
        }
      } else if (next < out.frames.size() &&
                 out.frames[next].ready_vsync <= slot) {
        have_pick = true;
      }
      PresentSlot ps;
      ps.vsync_index = slot;
      ps.present_time_s = vsync_time_s(slot);
      if (have_pick) {
        if (config_.policy == PresentLatePolicy::DropLate) {
          // Everything older than the newest ready
          // frame is superseded and dropped by name,
          // including frames not ready yet: showing
          // them after a newer frame would go backwards.
          for (std::size_t i = next; i < pick; ++i) {
            out.frames[i].dropped_late = true;
            ++out.dropped_count;
          }
        }
        PresentFrameOutcome& fo = out.frames[pick];
        fo.presented = true;
        fo.present_vsync = slot;
        ++out.presented_count;
        ps.frame_index = fo.frame_index;
        ps.decision = PresentSlotDecision::Present;
        last_shown = fo.frame_index;
        next = pick + 1;
      } else {
        // Nothing new ready: hold the previous frame.
        // (first_slot is a ready slot, so last_shown is
        // always set when this branch runs.)
        ps.frame_index = last_shown;
        ps.decision = PresentSlotDecision::RepeatPrevious;
        ++out.repeat_count;
      }
      out.slots.push_back(ps);
      if (next >= out.frames.size()) break;
    }
    out.hash = hash_result(out);
    return out;
  }

  // SequencerClock schedule: frame i is submitted at
  // i / clock.fps() (the clock's own frame grid) and
  // rendered in render_times_s[i]. The pacing config's
  // content_fps must match the clock, and the frame
  // count must fit the clock timeline; mismatches are
  // named, never rescaled silently. The clock itself
  // is only read (fps / frame_count), its transport
  // state is untouched. No real vsync is waited on.
  PresentPacingResult simulate_sequencer(
      const SequencerClock& clock,
      const std::vector<double>& render_times_s) const {
    PresentPacingResult out;
    if (!ok()) {
      out.error = error_;
      return out;
    }
    if (!clock.ok()) {
      out.error = clock.error();
      return out;
    }
    if (clock.frame_count() <= 0) {
      out.error = "PRESENT_PACING_CLOCK_EMPTY";
      return out;
    }
    if (std::abs(clock.fps() - config_.content_fps) > 1e-9) {
      out.error = "PRESENT_PACING_FPS_MISMATCH:clock=" +
                  std::to_string(clock.fps()) +
                  ":config=" +
                  std::to_string(config_.content_fps);
      return out;
    }
    if (render_times_s.size() >
        static_cast<std::size_t>(clock.frame_count())) {
      out.error = "PRESENT_PACING_FRAME_COUNT_EXCEEDS_CLOCK";
      return out;
    }
    std::vector<PresentFrameTiming> timings;
    timings.reserve(render_times_s.size());
    for (std::size_t i = 0; i < render_times_s.size(); ++i) {
      timings.push_back(
          {static_cast<std::int64_t>(i),
           static_cast<double>(i) / clock.fps(),
           render_times_s[i]});
    }
    return simulate(timings);
  }

 private:
  std::uint64_t hash_result(
      const PresentPacingResult& r) const {
    std::uint64_t h = 1469598103934665603ull;
    auto mix = [&h](std::uint64_t v) {
      h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
    };
    // Config is mixed in quantized, so changing refresh
    // rate / policy / budget changes the hash even when
    // the slot sequence happens to coincide.
    mix(static_cast<std::uint64_t>(
        std::llround(config_.refresh_hz * 1000.0)));
    mix(static_cast<std::uint64_t>(
        std::llround(config_.content_fps * 1000.0)));
    mix(static_cast<std::uint64_t>(config_.policy));
    mix(static_cast<std::uint64_t>(
        std::llround(frame_budget_s() * 1.0e6)));
    for (const PresentSlot& s : r.slots) {
      mix(static_cast<std::uint64_t>(s.vsync_index));
      mix(static_cast<std::uint64_t>(s.frame_index));
      mix(static_cast<std::uint64_t>(s.decision));
    }
    for (const PresentFrameOutcome& f : r.frames) {
      mix(static_cast<std::uint64_t>(f.frame_index));
      mix(f.presented ? 1u : 0u);
      mix(f.dropped_late ? 1u : 0u);
      mix(f.over_budget ? 1u : 0u);
      mix(static_cast<std::uint64_t>(f.present_vsync));
      mix(static_cast<std::uint64_t>(f.ready_vsync));
    }
    return h;
  }

  PresentPacingConfig config_;
  std::string error_;
};

// ============================ AICL+ =========================
// Batch package loading over aicl_package.h topo order.
enum class AiclBatchRollbackPolicy {
  AllOrNothing,  // any failure rolls the whole batch back
  KeepGood,      // successes stay, failures isolated
};
inline const char* aicl_batch_rollback_policy_name(
    AiclBatchRollbackPolicy p) {
  switch (p) {
    case AiclBatchRollbackPolicy::AllOrNothing:
      return "ALL_OR_NOTHING";
    case AiclBatchRollbackPolicy::KeepGood:
      return "KEEP_GOOD";
  }
  return "?";
}
enum class AiclBatchScriptOutcome {
  Loaded,
  Failed,
  DependencyFailed,  // downstream of a bad script, skipped
  RolledBack,        // loaded, then ALL_OR_NOTHING undid it
  RollbackFailed,    // unload hook refused; still loaded
};
inline const char* aicl_batch_script_outcome_name(
    AiclBatchScriptOutcome o) {
  switch (o) {
    case AiclBatchScriptOutcome::Loaded: return "LOADED";
    case AiclBatchScriptOutcome::Failed: return "FAILED";
    case AiclBatchScriptOutcome::DependencyFailed:
      return "DEPENDENCY_FAILED";
    case AiclBatchScriptOutcome::RolledBack:
      return "ROLLED_BACK";
    case AiclBatchScriptOutcome::RollbackFailed:
      return "ROLLBACK_FAILED";
  }
  return "?";
}

// One script to load, flattened from its package manifest
// in deterministic load order.
struct AiclBatchScript {
  std::string package_name;
  std::string path;          // package-relative .aicl/.aijs
  std::string content_hash;  // manifest-locked SHA-256 hex
};
// Explicit script-level dependency edge (the manifest
// only carries package dependencies; package edges are
// applied implicitly: a package's scripts depend on the
// dependency packages having loaded cleanly).
struct AiclScriptDependency {
  std::string path;
  std::string depends_on_path;
};

struct AiclScriptLoadResult {
  std::string error;  // "" = loaded
  // SHA-256 hex of the bytes actually loaded. Required:
  // the batch checks it against the manifest lock, so a
  // loader that cannot report what it loaded fails by
  // name instead of being trusted.
  std::string actual_content_hash;
};
// Injected loader. `load` executes/registers one script
// (real path: one AiclHotReloader per script file, poll
// it, map Reloaded/NoChange to success -- adapter lives
// in the caller/test TU). `unload` undoes a load (real
// path: destroy that script's hot reloader). unload may
// be empty only under KEEP_GOOD.
struct AiclBatchLoader {
  std::function<AiclScriptLoadResult(const AiclBatchScript&)>
      load;
  std::function<std::string(const AiclBatchScript&)> unload;
};

struct AiclBatchScriptResult {
  std::string package_name;
  std::string path;
  AiclBatchScriptOutcome outcome =
      AiclBatchScriptOutcome::Failed;
  std::string error;  // named detail for non-LOADED
  std::size_t load_order_index = 0;
};
struct AiclBatchLoadResult {
  // Batch-level refusal (bad manifests / edges / loader)
  // or AICL_BATCH_ROLLBACK_INCOMPLETE. Per-script
  // failures under KEEP_GOOD leave this empty; use
  // all_loaded() for the strict reading.
  std::string error;
  AiclBatchRollbackPolicy policy =
      AiclBatchRollbackPolicy::KeepGood;
  std::vector<std::string> package_load_order;
  std::vector<AiclBatchScriptResult> scripts;  // load order
  std::size_t loaded_count = 0;   // still loaded at return
  std::size_t failed_count = 0;
  std::size_t skipped_count = 0;  // DEPENDENCY_FAILED
  std::size_t rolled_back_count = 0;
  bool ok() const { return error.empty(); }
  bool all_loaded() const {
    return error.empty() && failed_count == 0 &&
           skipped_count == 0 && rolled_back_count == 0;
  }
};

// Load every script of every package in topological
// package order (aicl_resolve_packages: dependencies
// first, lexicographic tie-break), manifest order
// inside a package. Deterministic for a given input
// set. Refusals before any load: no packages, manifest
// / resolution errors (propagated by name), unknown or
// order-violating script edges, missing loader hooks.
// During the load: a failed script never stops
// independent scripts; downstream scripts are skipped
// DEPENDENCY_FAILED naming the bad upstream. Under
// ALL_OR_NOTHING every successfully loaded script is
// then unloaded in reverse load order.
inline AiclBatchLoadResult aicl_batch_load_packages(
    const std::vector<framework::AiclPackageManifest>&
        manifests,
    const std::vector<AiclScriptDependency>& script_deps,
    AiclBatchRollbackPolicy policy,
    const AiclBatchLoader& loader) {
  AiclBatchLoadResult out;
  out.policy = policy;
  if (policy != AiclBatchRollbackPolicy::AllOrNothing &&
      policy != AiclBatchRollbackPolicy::KeepGood) {
    out.error = "AICL_BATCH_POLICY_INVALID";
    return out;
  }
  if (manifests.empty()) {
    out.error = "AICL_BATCH_NO_PACKAGES";
    return out;
  }
  if (!loader.load) {
    out.error = "AICL_BATCH_LOADER_MISSING";
    return out;
  }
  if (policy == AiclBatchRollbackPolicy::AllOrNothing &&
      !loader.unload) {
    // Rollback without an unload hook would be faked;
    // refuse before loading anything.
    out.error = "AICL_BATCH_ROLLBACK_HOOK_MISSING";
    return out;
  }
  const framework::AiclPackageResolveResult resolved =
      framework::aicl_resolve_packages(manifests);
  if (!resolved.ok()) {
    out.error = resolved.error;
    return out;
  }
  out.package_load_order = resolved.load_order;
  auto find_manifest =
      [&manifests](const std::string& name) -> const
      framework::AiclPackageManifest* {
    for (const auto& m : manifests)
      if (m.name == name) return &m;
    return nullptr;
  };
  // Flatten in load order; remember each script's index
  // and each package's script index range.
  std::vector<AiclBatchScript> flat;
  std::vector<std::pair<std::string, std::vector<std::size_t>>>
      package_scripts;
  for (const std::string& name : resolved.load_order) {
    const framework::AiclPackageManifest* m =
        find_manifest(name);
    std::vector<std::size_t> idxs;
    for (const framework::AiclScriptEntry& s : m->scripts) {
      idxs.push_back(flat.size());
      flat.push_back({name, s.path, s.content_hash});
    }
    package_scripts.push_back({name, std::move(idxs)});
  }
  auto index_of = [&flat](const std::string& path) -> long {
    for (std::size_t i = 0; i < flat.size(); ++i)
      if (flat[i].path == path) return static_cast<long>(i);
    return -1;
  };
  // Dependency sets per script: explicit edges plus
  // package edges (every script of a dependency package
  // is upstream of every script of the dependent; an
  // empty dependency package contributes no upstream
  // and therefore cannot block). Edges must point
  // backwards in load order -- a forward edge would
  // contradict the topological order and is refused.
  std::vector<std::vector<std::size_t>> upstream(flat.size());
  auto add_edge = [&upstream](std::size_t from,
                              std::size_t to) {
    std::vector<std::size_t>& v = upstream[from];
    if (std::find(v.begin(), v.end(), to) == v.end())
      v.push_back(to);
  };
  for (const AiclScriptDependency& e : script_deps) {
    const long from = index_of(e.path);
    const long to = index_of(e.depends_on_path);
    if (from < 0) {
      out.error = "AICL_BATCH_DEPENDENCY_UNKNOWN_SCRIPT:" +
                  e.path;
      return out;
    }
    if (to < 0) {
      out.error = "AICL_BATCH_DEPENDENCY_UNKNOWN_SCRIPT:" +
                  e.depends_on_path;
      return out;
    }
    if (to >= from) {
      out.error = "AICL_BATCH_DEPENDENCY_ORDER_INVALID:" +
                  e.path + "->" + e.depends_on_path;
      return out;
    }
    add_edge(static_cast<std::size_t>(from),
             static_cast<std::size_t>(to));
  }
  for (const auto& [name, idxs] : package_scripts) {
    const framework::AiclPackageManifest* m =
        find_manifest(name);
    for (const framework::AiclPackageDependency& d :
         m->dependencies) {
      for (const auto& [dep_name, dep_idxs] :
           package_scripts) {
        if (dep_name != d.name) continue;
        for (std::size_t from : idxs)
          for (std::size_t to : dep_idxs) add_edge(from, to);
      }
    }
  }
  for (std::vector<std::size_t>& v : upstream)
    std::sort(v.begin(), v.end());

  out.scripts.reserve(flat.size());
  std::vector<std::size_t> loaded_idxs;  // for rollback
  bool any_bad = false;
  for (std::size_t i = 0; i < flat.size(); ++i) {
    AiclBatchScriptResult r;
    r.package_name = flat[i].package_name;
    r.path = flat[i].path;
    r.load_order_index = i;
    // Downstream of anything not cleanly loaded (failed
    // or itself skipped) is skipped by name, naming the
    // first bad upstream in load order.
    std::string bad_upstream;
    for (std::size_t up : upstream[i]) {
      if (out.scripts[up].outcome !=
          AiclBatchScriptOutcome::Loaded) {
        bad_upstream = flat[up].path;
        break;
      }
    }
    if (!bad_upstream.empty()) {
      r.outcome = AiclBatchScriptOutcome::DependencyFailed;
      r.error = "DEPENDENCY_FAILED:" + flat[i].path +
                ":upstream=" + bad_upstream;
      ++out.skipped_count;
      any_bad = true;
      out.scripts.push_back(std::move(r));
      continue;
    }
    const AiclScriptLoadResult lr = loader.load(flat[i]);
    if (!lr.error.empty()) {
      r.outcome = AiclBatchScriptOutcome::Failed;
      r.error = lr.error;
      ++out.failed_count;
      any_bad = true;
    } else if (lr.actual_content_hash.empty()) {
      r.outcome = AiclBatchScriptOutcome::Failed;
      r.error = "AICL_BATCH_CONTENT_HASH_UNREPORTED:" +
                flat[i].path;
      ++out.failed_count;
      any_bad = true;
      // It may actually be loaded; undo it if we can so
      // a failed outcome never leaves a live script
      // behind under either policy.
      if (loader.unload) loader.unload(flat[i]);
    } else if (lr.actual_content_hash != flat[i].content_hash) {
      r.outcome = AiclBatchScriptOutcome::Failed;
      r.error = "AICL_BATCH_CONTENT_HASH_MISMATCH:" +
                flat[i].path;
      ++out.failed_count;
      any_bad = true;
      if (loader.unload) loader.unload(flat[i]);
    } else {
      r.outcome = AiclBatchScriptOutcome::Loaded;
      loaded_idxs.push_back(i);
    }
    out.scripts.push_back(std::move(r));
  }

  if (policy == AiclBatchRollbackPolicy::AllOrNothing &&
      any_bad) {
    // Reverse load order, every batch-loaded script.
    std::string incomplete;
    for (auto it = loaded_idxs.rbegin();
         it != loaded_idxs.rend(); ++it) {
      AiclBatchScriptResult& r = out.scripts[*it];
      const std::string uerr = loader.unload(flat[*it]);
      if (uerr.empty()) {
        r.outcome = AiclBatchScriptOutcome::RolledBack;
        r.error = "ROLLED_BACK:" + flat[*it].path;
        ++out.rolled_back_count;
      } else {
        r.outcome = AiclBatchScriptOutcome::RollbackFailed;
        r.error = "ROLLBACK_FAILED:" + flat[*it].path +
                  ":" + uerr;
        if (incomplete.empty()) incomplete = flat[*it].path;
      }
    }
    if (!incomplete.empty())
      out.error = "AICL_BATCH_ROLLBACK_INCOMPLETE:" +
                  incomplete;
  }
  out.loaded_count = 0;
  for (const AiclBatchScriptResult& r : out.scripts)
    if (r.outcome == AiclBatchScriptOutcome::Loaded ||
        r.outcome == AiclBatchScriptOutcome::RollbackFailed)
      ++out.loaded_count;
  return out;
}

// ============================ M11+ ==========================
// Asset import pipeline data layer: glTF import task ->
// licence gate (advance9 FormalAssetGate) -> LOD job
// queue. LOD generation is a caller executor; this
// header fabricates no asset and no LOD output.
enum class ImportTaskState { Queued, Running, Done, Failed };
inline const char* import_task_state_name(ImportTaskState s) {
  switch (s) {
    case ImportTaskState::Queued: return "QUEUED";
    case ImportTaskState::Running: return "RUNNING";
    case ImportTaskState::Done: return "DONE";
    case ImportTaskState::Failed: return "FAILED";
  }
  return "?";
}
enum class ImportTaskStage {
  Import,         // queued / being gated
  LodGeneration,  // gate passed, LOD job exists
  Complete,       // DONE or FAILED (see state + reason)
};
inline const char* import_task_stage_name(ImportTaskStage s) {
  switch (s) {
    case ImportTaskStage::Import: return "IMPORT";
    case ImportTaskStage::LodGeneration:
      return "LOD_GENERATION";
    case ImportTaskStage::Complete: return "COMPLETE";
  }
  return "?";
}

struct AssetImportTaskInput {
  std::string task_id;
  FormalAssetCandidate candidate;  // gate input, as advance9
  int priority = 0;  // higher runs first; ties by sequence
};
struct AssetImportTask {
  std::string task_id;
  FormalAssetCandidate candidate;
  int priority = 0;
  std::size_t sequence = 0;  // enqueue order, tie-break
  ImportTaskState state = ImportTaskState::Queued;
  ImportTaskStage stage = ImportTaskStage::Import;
  std::string failure_reason;  // named, when FAILED
  std::string lod_job_id;      // set only after gate pass
};
struct LodGenerationJob {
  std::string job_id;  // "lod:<task_id>"
  std::string task_id;
  std::string requirement_id;
  int lod_levels = 0;  // incl. LOD0, from the candidate
  int priority = 0;
  std::size_t sequence = 0;
  ImportTaskState state = ImportTaskState::Queued;
  std::string failure_reason;
};
// Caller-supplied LOD generator: "" = generated, else a
// named failure reason. The pipeline never invents one.
using LodExecutor =
    std::function<std::string(const LodGenerationJob&)>;

struct ImportStepResult {
  std::string error;    // queue-level named refusal
  std::string task_id;  // task/job processed, if any
  bool ok() const { return error.empty(); }
};
struct ImportPipelineSummary {
  std::string error;
  std::size_t done_count = 0;
  std::size_t failed_count = 0;
  std::size_t lod_done_count = 0;
  std::size_t lod_failed_count = 0;
  // Deterministic event log, e.g. "GATE_PASSED:<task>",
  // "IMPORT_FAILED:<task>:<reason>", "LOD_DONE:<task>".
  std::vector<std::string> events;
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

class AssetImportPipeline {
 public:
  // Default: the Diamond Beach formal requirements --
  // formal_assets_present() is 0 and stays 0 until a
  // real, licensed, non-synthetic file passes the gate.
  explicit AssetImportPipeline(
      std::vector<FormalAssetRequirement> requirements =
          diamond_beach_formal_requirements(),
      FormalGateFileReader reader = formal_gate_read_file_fs)
      : gate_(std::move(requirements), std::move(reader)) {}

  bool ok() const { return gate_.ok(); }
  const std::string& error() const { return gate_.error(); }
  const FormalAssetGate& gate() const { return gate_; }
  int formal_assets_present() const {
    return gate_.present_count();
  }
  const std::vector<AssetImportTask>& tasks() const {
    return tasks_;
  }
  const std::vector<LodGenerationJob>& lod_jobs() const {
    return lod_jobs_;
  }
  const AssetImportTask* find_task(
      const std::string& task_id) const {
    for (const AssetImportTask& t : tasks_)
      if (t.task_id == task_id) return &t;
    return nullptr;
  }

  // Enqueue one glTF import task. Structural refusals
  // are named and enqueue nothing: empty/duplicate id,
  // non-glTF format (this pipeline imports binary glTF
  // only; textures/audio have their own routes and are
  // not silently funnelled through LOD generation).
  // Licence/spec/synthetic checks belong to the gate
  // step, so a synthetic candidate enqueues and then
  // fails by name at the gate, visibly, in the task
  // record -- it is never dropped silently either.
  std::string enqueue(const AssetImportTaskInput& input) {
    if (!ok()) return error();
    if (input.task_id.empty())
      return "IMPORT_TASK_ID_EMPTY";
    if (find_task(input.task_id) != nullptr)
      return "IMPORT_TASK_ID_DUPLICATE:" + input.task_id;
    if (input.candidate.format != "glb")
      return "IMPORT_FORMAT_NOT_GLTF:" + input.task_id +
             ":format=" + input.candidate.format;
    AssetImportTask t;
    t.task_id = input.task_id;
    t.candidate = input.candidate;
    t.priority = input.priority;
    t.sequence = next_sequence_++;
    tasks_.push_back(std::move(t));
    return "";
  }

  // Deterministic queue views: QUEUED ids in the order
  // they will run (priority desc, sequence asc).
  std::vector<std::string> queued_import_order() const {
    std::vector<const AssetImportTask*> q;
    for (const AssetImportTask& t : tasks_)
      if (t.state == ImportTaskState::Queued) q.push_back(&t);
    std::sort(q.begin(), q.end(),
              [](const AssetImportTask* a,
                 const AssetImportTask* b) {
                if (a->priority != b->priority)
                  return a->priority > b->priority;
                return a->sequence < b->sequence;
              });
    std::vector<std::string> ids;
    for (const AssetImportTask* t : q) ids.push_back(t->task_id);
    return ids;
  }
  std::vector<std::string> queued_lod_order() const {
    std::vector<const LodGenerationJob*> q;
    for (const LodGenerationJob& j : lod_jobs_)
      if (j.state == ImportTaskState::Queued) q.push_back(&j);
    std::sort(q.begin(), q.end(),
              [](const LodGenerationJob* a,
                 const LodGenerationJob* b) {
                if (a->priority != b->priority)
                  return a->priority > b->priority;
                return a->sequence < b->sequence;
              });
    std::vector<std::string> ids;
    for (const LodGenerationJob* j : q) ids.push_back(j->job_id);
    return ids;
  }

  // Run the next import task through the licence gate.
  // Gate pass: task -> RUNNING/LOD_GENERATION and a
  // QUEUED LOD job is created. Gate refusal (licence
  // route/file, spec budget, hash, synthetic, ...):
  // task -> FAILED with the gate's named reason and NO
  // LOD job is created -- unlicensed material never
  // reaches LOD generation.
  ImportStepResult process_next_import() {
    ImportStepResult out;
    if (!ok()) {
      out.error = error();
      return out;
    }
    AssetImportTask* task = next_queued_task();
    if (task == nullptr) {
      out.error = "IMPORT_QUEUE_EMPTY";
      return out;
    }
    out.task_id = task->task_id;
    task->state = ImportTaskState::Running;
    const std::string gate_error =
        gate_.register_candidate(task->candidate);
    if (!gate_error.empty()) {
      task->state = ImportTaskState::Failed;
      task->stage = ImportTaskStage::Complete;
      task->failure_reason = gate_error;
      events_.push_back("IMPORT_FAILED:" + task->task_id +
                        ":" + gate_error);
      return out;
    }
    LodGenerationJob job;
    job.job_id = "lod:" + task->task_id;
    job.task_id = task->task_id;
    job.requirement_id = task->candidate.requirement_id;
    job.lod_levels = task->candidate.lod_levels;
    job.priority = task->priority;
    job.sequence = next_sequence_++;
    task->lod_job_id = job.job_id;
    task->stage = ImportTaskStage::LodGeneration;
    lod_jobs_.push_back(std::move(job));
    events_.push_back("GATE_PASSED:" + task->task_id);
    return out;
  }

  // Run the next LOD job through the caller executor.
  // No executor: named refusal, job stays QUEUED (LOD
  // output is never fabricated by the data layer).
  // Executor failure: job and its task FAILED with the
  // executor's named reason. Success: both DONE.
  ImportStepResult process_next_lod(
      const LodExecutor& executor) {
    ImportStepResult out;
    if (!ok()) {
      out.error = error();
      return out;
    }
    LodGenerationJob* job = next_queued_lod();
    if (job == nullptr) {
      out.error = "LOD_QUEUE_EMPTY";
      return out;
    }
    out.task_id = job->task_id;
    if (!executor) {
      out.error = "LOD_EXECUTOR_MISSING";
      return out;
    }
    job->state = ImportTaskState::Running;
    const std::string exec_error = executor(*job);
    AssetImportTask* task = find_task_mut(job->task_id);
    if (!exec_error.empty()) {
      job->state = ImportTaskState::Failed;
      job->failure_reason = exec_error;
      if (task != nullptr) {
        task->state = ImportTaskState::Failed;
        task->stage = ImportTaskStage::Complete;
        task->failure_reason = exec_error;
      }
      events_.push_back("LOD_FAILED:" + job->task_id + ":" +
                        exec_error);
      return out;
    }
    job->state = ImportTaskState::Done;
    if (task != nullptr) {
      task->state = ImportTaskState::Done;
      task->stage = ImportTaskStage::Complete;
    }
    events_.push_back("LOD_DONE:" + job->task_id);
    return out;
  }

  // Drain both queues deterministically: imports first
  // in queue order (each gate pass enqueues its LOD
  // job), then LOD jobs in queue order. Same inputs +
  // same executor behaviour -> same events and hash.
  ImportPipelineSummary run_all(const LodExecutor& executor) {
    ImportPipelineSummary out;
    if (!ok()) {
      out.error = error();
      return out;
    }
    while (next_queued_task() != nullptr) {
      const ImportStepResult step = process_next_import();
      if (!step.ok()) {
        out.error = step.error;
        return out;
      }
    }
    while (next_queued_lod() != nullptr) {
      const ImportStepResult step = process_next_lod(executor);
      if (!step.ok()) {
        // e.g. LOD_EXECUTOR_MISSING: jobs stay QUEUED,
        // reported, not silently marked done.
        out.error = step.error;
        break;
      }
    }
    for (const AssetImportTask& t : tasks_) {
      if (t.state == ImportTaskState::Done) ++out.done_count;
      if (t.state == ImportTaskState::Failed)
        ++out.failed_count;
    }
    for (const LodGenerationJob& j : lod_jobs_) {
      if (j.state == ImportTaskState::Done)
        ++out.lod_done_count;
      if (j.state == ImportTaskState::Failed)
        ++out.lod_failed_count;
    }
    out.events = events_;
    std::uint64_t h = 1469598103934665603ull;
    auto mix = [&h](std::uint64_t v) {
      h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
    };
    for (const std::string& e : out.events)
      for (unsigned char c : e) mix(c);
    for (const AssetImportTask& t : tasks_) {
      mix(static_cast<std::uint64_t>(t.state));
      mix(static_cast<std::uint64_t>(t.priority));
      mix(static_cast<std::uint64_t>(t.sequence));
    }
    out.hash = h;
    return out;
  }

 private:
  AssetImportTask* next_queued_task() {
    AssetImportTask* best = nullptr;
    for (AssetImportTask& t : tasks_) {
      if (t.state != ImportTaskState::Queued) continue;
      if (best == nullptr || t.priority > best->priority ||
          (t.priority == best->priority &&
           t.sequence < best->sequence))
        best = &t;
    }
    return best;
  }
  LodGenerationJob* next_queued_lod() {
    LodGenerationJob* best = nullptr;
    for (LodGenerationJob& j : lod_jobs_) {
      if (j.state != ImportTaskState::Queued) continue;
      if (best == nullptr || j.priority > best->priority ||
          (j.priority == best->priority &&
           j.sequence < best->sequence))
        best = &j;
    }
    return best;
  }
  AssetImportTask* find_task_mut(const std::string& task_id) {
    for (AssetImportTask& t : tasks_)
      if (t.task_id == task_id) return &t;
    return nullptr;
  }

  FormalAssetGate gate_;
  std::vector<AssetImportTask> tasks_;
  std::vector<LodGenerationJob> lod_jobs_;
  std::vector<std::string> events_;
  std::size_t next_sequence_ = 0;
};

}  // namespace wf::milestone
