#pragma once

// Shuttleforge editor step 6 (fifty-sixth cut, 2026-12-26):
// Sequencer panel, data layer over the M10 unified
// multi-track sequencer (wf::milestone::Sequencer in
// render/m8_m11_advance.h: TrackKind rows, SeqClip with
// named scalar channels of SeqKey, SeqEvent cues,
// blended evaluate). The panel owns the editor state the
// M10 layer deliberately lacks: track rows (mute/lock),
// clip placement and keyframe editing with named
// refusals, a playhead with frame snapping, work range,
// loop and playback rate. Playback advance is
// caller-driven with an explicit dt (no wall clock, no
// audio device), so the same edit/advance sequence always
// lands on the same playhead; building the M10 Sequencer
// excludes muted tracks and is deterministic (track id,
// clip start, clip id). Header-only; real-window panel
// and real playback clock/audio NOT_VERIFIED.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance.h"

namespace wf::editor::sequencer56 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealPlaybackVerified = false;
inline constexpr double kDefaultDurationS = 10.0;
inline constexpr double kDefaultFps = 30.0;
inline constexpr double kMaxFps = 240.0;
inline constexpr double kMaxRate = 8.0;

using wf::milestone::Ease;
using wf::milestone::SeqClip;
using wf::milestone::SeqEvent;
using wf::milestone::SeqKey;
using wf::milestone::SeqSnapshot;
using wf::milestone::TrackKind;

inline const char* track_kind_name(TrackKind k) {
  switch (k) {
    case TrackKind::Camera: return "camera";
    case TrackKind::Transform: return "transform";
    case TrackKind::Material: return "material";
    case TrackKind::AudioEvent: return "audio_event";
    case TrackKind::Subtitle: return "subtitle";
  }
  return "?";
}

struct PanelTrack {
  std::uint64_t id = 0;
  TrackKind kind = TrackKind::Transform;
  std::string name;
  bool muted = false;   // excluded from the built Sequencer
  bool locked = false;  // clips on it refuse edits
};
struct PanelClip {
  std::uint64_t id = 0;
  std::uint64_t track_id = 0;
  SeqClip clip;  // clip.kind must equal the track kind
};
struct PanelRemoveResult {
  std::string error;
  std::size_t removed_clips = 0;
  bool ok() const { return error.empty(); }
};
struct SeekResult {
  std::string error;
  double time_s = 0.0;
  bool clamped = false;
  bool ok() const { return error.empty(); }
};
struct AdvanceResult {
  std::string error;
  double time_s = 0.0;
  std::uint64_t loops = 0;  // range wraps in this advance
  bool ended = false;       // hit the end, now paused there
  bool moved = false;
  bool ok() const { return error.empty(); }
};
struct BuildResult {
  std::string error;
  wf::milestone::Sequencer sequencer;
  std::size_t clips_included = 0;
  std::size_t clips_muted_out = 0;
  bool ok() const { return error.empty(); }
};
struct EvalResult {
  std::string error;
  SeqSnapshot snapshot;
  bool ok() const { return error.empty(); }
};
// One keyframe as the panel draws it (global time).
struct KeyMarker {
  std::uint64_t clip_id = 0;
  std::uint64_t track_id = 0;
  std::string channel;
  double global_t = 0.0;
  double value = 0.0;
};
struct EventMarker {
  std::uint64_t clip_id = 0;
  std::uint64_t track_id = 0;
  double global_t = 0.0;
  double duration_s = 0.0;
  std::string id;
};

class SequencerPanel {
 public:
  SequencerPanel() = default;
  SequencerPanel(double duration_s, double fps)
      : duration_s_(duration_s), fps_(fps) {}

  double duration_s() const { return duration_s_; }
  double fps() const { return fps_; }
  double playhead_s() const { return playhead_s_; }
  bool playing() const { return playing_; }
  bool loop() const { return loop_; }
  double rate() const { return rate_; }
  bool has_range() const { return has_range_; }
  double range_in_s() const { return range_in_s_; }
  double range_out_s() const { return range_out_s_; }
  std::uint64_t revision() const { return revision_; }
  const std::vector<PanelTrack>& tracks() const { return tracks_; }
  const std::vector<PanelClip>& clips() const { return clips_; }
  const PanelTrack* find_track(std::uint64_t id) const {
    for (const PanelTrack& t : tracks_)
      if (t.id == id) return &t;
    return nullptr;
  }
  const PanelClip* find_clip(std::uint64_t id) const {
    for (const PanelClip& c : clips_)
      if (c.id == id) return &c;
    return nullptr;
  }
  std::int64_t playhead_frame() const {
    return static_cast<std::int64_t>(
        std::llround(playhead_s_ * fps_));
  }
  double range_start_s() const {
    return has_range_ ? range_in_s_ : 0.0;
  }
  double range_end_s() const {
    return has_range_ ? range_out_s_ : duration_s_;
  }

  // "" when the panel state is usable. Constructor values
  // are checked here, not silently fixed.
  std::string validate_panel() const {
    if (!std::isfinite(duration_s_) || !(duration_s_ > 0.0))
      return "SequencerPanelDurationInvalid:duration=" +
             std::to_string(duration_s_);
    if (!std::isfinite(fps_) || !(fps_ > 0.0) || fps_ > kMaxFps)
      return "SequencerPanelFpsInvalid:fps=" +
             std::to_string(fps_) + ":range=0<fps<=" +
             std::to_string(kMaxFps);
    if (!std::isfinite(playhead_s_) || playhead_s_ < 0.0 ||
        playhead_s_ > duration_s_)
      return "SequencerPanelPlayheadOutOfRange:time=" +
             std::to_string(playhead_s_);
    if (has_range_ &&
        !(range_in_s_ >= 0.0 && range_in_s_ < range_out_s_ &&
          range_out_s_ <= duration_s_))
      return "SequencerPanelRangeInvalid:in=" +
             std::to_string(range_in_s_) + ":out=" +
             std::to_string(range_out_s_);
    return "";
  }

  std::string set_duration(double duration_s) {
    const std::string v = validate_panel();
    if (!v.empty()) return v;
    if (!std::isfinite(duration_s) || !(duration_s > 0.0))
      return "SequencerPanelDurationInvalid:duration=" +
             std::to_string(duration_s);
    for (const PanelClip& c : clips_)
      if (c.clip.end_s > duration_s)
        return "SequencerPanelDurationShrinksBelowClips:clip=" +
               std::to_string(c.id) + ":clip_end=" +
               std::to_string(c.clip.end_s);
    if (has_range_ && range_out_s_ > duration_s)
      return "SequencerPanelDurationShrinksBelowRange:out=" +
             std::to_string(range_out_s_);
    duration_s_ = duration_s;
    if (playhead_s_ > duration_s_) playhead_s_ = duration_s_;
    ++revision_;
    return "";
  }
  std::string set_fps(double fps) {
    if (!std::isfinite(fps) || !(fps > 0.0) || fps > kMaxFps)
      return "SequencerPanelFpsInvalid:fps=" +
             std::to_string(fps);
    fps_ = fps;
    ++revision_;
    return "";
  }
  std::string set_range(double in_s, double out_s) {
    const std::string v = validate_panel();
    if (!v.empty()) return v;
    if (!std::isfinite(in_s) || !std::isfinite(out_s) ||
        in_s < 0.0 || !(in_s < out_s) || out_s > duration_s_)
      return "SequencerPanelRangeInvalid:in=" +
             std::to_string(in_s) + ":out=" +
             std::to_string(out_s) + ":duration=" +
             std::to_string(duration_s_);
    range_in_s_ = in_s;
    range_out_s_ = out_s;
    has_range_ = true;
    ++revision_;
    return "";
  }
  std::string clear_range() {
    has_range_ = false;
    range_in_s_ = 0.0;
    range_out_s_ = 0.0;
    ++revision_;
    return "";
  }
  std::string set_loop(bool loop) {
    loop_ = loop;
    ++revision_;
    return "";
  }
  std::string set_rate(double rate) {
    if (!std::isfinite(rate) || rate == 0.0 ||
        std::fabs(rate) > kMaxRate)
      return "SequencerPanelRateInvalid:rate=" +
             std::to_string(rate) + ":range=-8..8_excluding_0";
    rate_ = rate;
    ++revision_;
    return "";
  }

  // ---- playhead / transport ---------------------------------
  SeekResult seek(double t) {
    SeekResult out;
    out.error = validate_panel();
    if (!out.error.empty()) return out;
    if (!std::isfinite(t)) {
      out.error =
          "SequencerPanelSeekNotFinite:time=" + std::to_string(t);
      return out;
    }
    const double clamped =
        std::clamp(t, 0.0, duration_s_);
    out.clamped = clamped != t;
    playhead_s_ = clamped;
    out.time_s = playhead_s_;
    ++revision_;
    return out;
  }
  SeekResult seek_frame(std::int64_t frame) {
    const std::string v = validate_panel();
    if (!v.empty()) {
      SeekResult out;
      out.error = v;
      return out;
    }
    return seek(static_cast<double>(frame) / fps_);
  }
  SeekResult step_frames(std::int64_t frames) {
    const std::string v = validate_panel();
    if (!v.empty()) {
      SeekResult out;
      out.error = v;
      return out;
    }
    return seek(playhead_s_ +
                static_cast<double>(frames) / fps_);
  }
  std::string play() {
    const std::string v = validate_panel();
    if (!v.empty()) return v;
    // Pressing play at the very end restarts the range,
    // like a real sequencer; reported via playhead move.
    if (!loop_ && playhead_s_ >= range_end_s())
      playhead_s_ = range_start_s();
    playing_ = true;
    ++revision_;
    return "";
  }
  std::string pause() {
    playing_ = false;
    ++revision_;
    return "";
  }
  std::string stop() {
    playing_ = false;
    playhead_s_ = range_start_s();
    ++revision_;
    return "";
  }
  // Caller-driven clock: dt is supplied, never read from
  // the wall. Paused advance is a named refusal, not a
  // silent no-op. Loop wraps inside the work range (or
  // the whole duration); without loop the playhead parks
  // at the range end and playing clears. Negative rate
  // plays backwards with the same rules mirrored.
  AdvanceResult advance(double dt_s) {
    AdvanceResult out;
    out.error = validate_panel();
    if (!out.error.empty()) return out;
    if (!playing_) {
      out.error = "SequencerPanelAdvanceWhilePaused:time=" +
                  std::to_string(playhead_s_);
      out.time_s = playhead_s_;
      return out;
    }
    if (!std::isfinite(dt_s) || dt_s < 0.0) {
      out.error = "SequencerPanelAdvanceDtInvalid:dt=" +
                  std::to_string(dt_s);
      out.time_s = playhead_s_;
      return out;
    }
    const double lo = range_start_s();
    const double hi = range_end_s();
    const double span = hi - lo;
    double t = playhead_s_ + dt_s * rate_;
    out.moved = dt_s > 0.0;
    if (rate_ > 0.0 && t >= hi) {
      if (loop_ && span > 0.0) {
        const double over = t - lo;
        out.loops = static_cast<std::uint64_t>(over / span);
        t = lo + std::fmod(over, span);
      } else {
        t = hi;
        out.ended = true;
        playing_ = false;
      }
    } else if (rate_ < 0.0 && t <= lo) {
      if (loop_ && span > 0.0) {
        const double over = hi - t;
        out.loops = static_cast<std::uint64_t>(over / span);
        t = hi - std::fmod(over, span);
        if (t >= hi) t = lo;  // exact multiple lands on lo
      } else {
        t = lo;
        out.ended = true;
        playing_ = false;
      }
    }
    playhead_s_ = std::clamp(t, 0.0, duration_s_);
    out.time_s = playhead_s_;
    ++revision_;
    return out;
  }

  // ---- tracks / clips ---------------------------------------
  std::string add_track(PanelTrack track) {
    if (track.id == 0) return "SequencerPanelTrackIdZero";
    if (find_track(track.id))
      return "SequencerPanelDuplicateTrackId:id=" +
             std::to_string(track.id);
    if (track.name.empty())
      return "SequencerPanelTrackNameEmpty:id=" +
             std::to_string(track.id);
    tracks_.push_back(std::move(track));
    ++revision_;
    return "";
  }
  PanelRemoveResult remove_track(std::uint64_t id) {
    PanelRemoveResult out;
    auto it = std::find_if(tracks_.begin(), tracks_.end(),
                           [&](const PanelTrack& t) {
                             return t.id == id;
                           });
    if (it == tracks_.end()) {
      out.error =
          "SequencerPanelTrackMissing:id=" + std::to_string(id);
      return out;
    }
    if (it->locked) {
      out.error =
          "SequencerPanelTrackLocked:id=" + std::to_string(id);
      return out;
    }
    const std::size_t before = clips_.size();
    clips_.erase(std::remove_if(clips_.begin(), clips_.end(),
                                [&](const PanelClip& c) {
                                  return c.track_id == id;
                                }),
                 clips_.end());
    out.removed_clips = before - clips_.size();
    tracks_.erase(it);
    ++revision_;
    return out;
  }
  std::string set_track_muted(std::uint64_t id, bool muted) {
    for (PanelTrack& t : tracks_) {
      if (t.id != id) continue;
      t.muted = muted;
      ++revision_;
      return "";
    }
    return "SequencerPanelTrackMissing:id=" + std::to_string(id);
  }
  std::string set_track_locked(std::uint64_t id, bool locked) {
    for (PanelTrack& t : tracks_) {
      if (t.id != id) continue;
      t.locked = locked;
      ++revision_;
      return "";
    }
    return "SequencerPanelTrackMissing:id=" + std::to_string(id);
  }

  std::string add_clip(PanelClip clip) {
    const std::string v = validate_panel();
    if (!v.empty()) return v;
    if (clip.id == 0) return "SequencerPanelClipIdZero";
    if (find_clip(clip.id))
      return "SequencerPanelDuplicateClipId:id=" +
             std::to_string(clip.id);
    const PanelTrack* track = find_track(clip.track_id);
    if (!track)
      return "SequencerPanelClipTrackMissing:track=" +
             std::to_string(clip.track_id);
    if (track->locked)
      return "SequencerPanelTrackLocked:id=" +
             std::to_string(clip.track_id);
    if (clip.clip.kind != track->kind)
      return "SequencerPanelClipKindMismatch:clip=" +
             std::to_string(clip.id) + ":clip_kind=" +
             track_kind_name(clip.clip.kind) + ":track_kind=" +
             track_kind_name(track->kind);
    const std::string cerr = check_clip(clip.clip);
    if (!cerr.empty()) return cerr;
    clips_.push_back(std::move(clip));
    ++revision_;
    return "";
  }
  PanelRemoveResult remove_clip(std::uint64_t id) {
    PanelRemoveResult out;
    auto it = std::find_if(clips_.begin(), clips_.end(),
                           [&](const PanelClip& c) {
                             return c.id == id;
                           });
    if (it == clips_.end()) {
      out.error =
          "SequencerPanelClipMissing:id=" + std::to_string(id);
      return out;
    }
    if (const PanelTrack* t = find_track(it->track_id);
        t && t->locked) {
      out.error = "SequencerPanelTrackLocked:id=" +
                  std::to_string(it->track_id);
      return out;
    }
    clips_.erase(it);
    out.removed_clips = 1;
    ++revision_;
    return out;
  }
  // Move keeps clip length and clip-local keys/events.
  std::string move_clip(std::uint64_t id, double new_start_s) {
    PanelClip* c = find_clip_mut(id);
    if (!c)
      return "SequencerPanelClipMissing:id=" + std::to_string(id);
    if (const std::string e = check_clip_editable(*c);
        !e.empty())
      return e;
    const double length = c->clip.end_s - c->clip.start_s;
    SeqClip moved = c->clip;
    moved.start_s = new_start_s;
    moved.end_s = new_start_s + length;
    const std::string cerr = check_clip(moved);
    if (!cerr.empty()) return cerr;
    c->clip.start_s = moved.start_s;
    c->clip.end_s = moved.end_s;
    ++revision_;
    return "";
  }
  // Trim refuses to cut authored keys/events: shrink past
  // one is named, never silently dropped.
  std::string trim_clip(std::uint64_t id, double new_start_s,
                        double new_end_s) {
    PanelClip* c = find_clip_mut(id);
    if (!c)
      return "SequencerPanelClipMissing:id=" + std::to_string(id);
    if (const std::string e = check_clip_editable(*c);
        !e.empty())
      return e;
    SeqClip trimmed = c->clip;
    trimmed.start_s = new_start_s;
    trimmed.end_s = new_end_s;
    const std::string cerr = check_clip(trimmed);
    if (!cerr.empty()) return cerr;
    c->clip.start_s = new_start_s;
    c->clip.end_s = new_end_s;
    ++revision_;
    return "";
  }

  // ---- keyframes --------------------------------------------
  std::string add_key(std::uint64_t clip_id,
                      const std::string& channel, SeqKey key) {
    PanelClip* c = find_clip_mut(clip_id);
    if (!c)
      return "SequencerPanelClipMissing:id=" +
             std::to_string(clip_id);
    if (const std::string e = check_clip_editable(*c);
        !e.empty())
      return e;
    if (channel.empty()) return "SequencerPanelChannelNameEmpty";
    const std::string kerr = check_key(c->clip, key);
    if (!kerr.empty()) return kerr;
    std::vector<SeqKey>& keys = c->clip.channels[channel];
    for (const SeqKey& k : keys)
      if (k.t == key.t)
        return "SequencerPanelKeyDuplicateTime:clip=" +
               std::to_string(clip_id) + ":channel=" + channel +
               ":t=" + std::to_string(key.t);
    const auto pos = std::lower_bound(
        keys.begin(), keys.end(), key.t,
        [](const SeqKey& k, double t) { return k.t < t; });
    keys.insert(pos, key);
    ++revision_;
    return "";
  }
  std::string remove_key(std::uint64_t clip_id,
                         const std::string& channel, double t) {
    PanelClip* c = find_clip_mut(clip_id);
    if (!c)
      return "SequencerPanelClipMissing:id=" +
             std::to_string(clip_id);
    if (const std::string e = check_clip_editable(*c);
        !e.empty())
      return e;
    auto cit = c->clip.channels.find(channel);
    if (cit == c->clip.channels.end())
      return "SequencerPanelChannelMissing:clip=" +
             std::to_string(clip_id) + ":channel=" + channel;
    auto& keys = cit->second;
    auto it = std::find_if(keys.begin(), keys.end(),
                           [&](const SeqKey& k) {
                             return k.t == t;
                           });
    if (it == keys.end())
      return "SequencerPanelKeyMissing:clip=" +
             std::to_string(clip_id) + ":channel=" + channel +
             ":t=" + std::to_string(t);
    keys.erase(it);
    if (keys.empty()) c->clip.channels.erase(cit);
    ++revision_;
    return "";
  }
  std::string move_key(std::uint64_t clip_id,
                       const std::string& channel, double old_t,
                       double new_t) {
    PanelClip* c = find_clip_mut(clip_id);
    if (!c)
      return "SequencerPanelClipMissing:id=" +
             std::to_string(clip_id);
    if (const std::string e = check_clip_editable(*c);
        !e.empty())
      return e;
    auto cit = c->clip.channels.find(channel);
    if (cit == c->clip.channels.end())
      return "SequencerPanelChannelMissing:clip=" +
             std::to_string(clip_id) + ":channel=" + channel;
    SeqKey moved;
    bool found = false;
    for (const SeqKey& k : cit->second)
      if (k.t == old_t) {
        moved = k;
        found = true;
      }
    if (!found)
      return "SequencerPanelKeyMissing:clip=" +
             std::to_string(clip_id) + ":channel=" + channel +
             ":t=" + std::to_string(old_t);
    moved.t = new_t;
    const std::string kerr = check_key(c->clip, moved);
    if (!kerr.empty()) return kerr;
    for (const SeqKey& k : cit->second)
      if (k.t == new_t && new_t != old_t)
        return "SequencerPanelKeyDuplicateTime:clip=" +
               std::to_string(clip_id) + ":channel=" + channel +
               ":t=" + std::to_string(new_t);
    auto& keys = cit->second;
    keys.erase(std::remove_if(keys.begin(), keys.end(),
                              [&](const SeqKey& k) {
                                return k.t == old_t;
                              }),
               keys.end());
    const auto pos = std::lower_bound(
        keys.begin(), keys.end(), new_t,
        [](const SeqKey& k, double t) { return k.t < t; });
    keys.insert(pos, moved);
    ++revision_;
    return "";
  }

  // ---- build / evaluate / markers ---------------------------
  BuildResult build() const {
    BuildResult out;
    out.error = validate_panel();
    if (!out.error.empty()) return out;
    std::vector<const PanelClip*> sorted;
    for (const PanelClip& c : clips_) sorted.push_back(&c);
    std::sort(sorted.begin(), sorted.end(),
              [](const PanelClip* a, const PanelClip* b) {
                if (a->track_id != b->track_id)
                  return a->track_id < b->track_id;
                if (a->clip.start_s != b->clip.start_s)
                  return a->clip.start_s < b->clip.start_s;
                return a->id < b->id;
              });
    for (const PanelClip* c : sorted) {
      const PanelTrack* t = find_track(c->track_id);
      if (t && t->muted) {
        ++out.clips_muted_out;
        continue;
      }
      out.sequencer.clips.push_back(c->clip);
      ++out.clips_included;
    }
    return out;
  }
  EvalResult evaluate_at(double t, double prev_t) const {
    EvalResult out;
    out.error = validate_panel();
    if (!out.error.empty()) return out;
    if (!std::isfinite(t) || t < 0.0 || t > duration_s_ ||
        !std::isfinite(prev_t)) {
      out.error = "SequencerPanelEvaluateTimeInvalid:t=" +
                  std::to_string(t) + ":prev_t=" +
                  std::to_string(prev_t) + ":duration=" +
                  std::to_string(duration_s_);
      return out;
    }
    BuildResult built = build();
    if (!built.ok()) {
      out.error = built.error;
      return out;
    }
    out.snapshot = built.sequencer.evaluate(t, prev_t);
    return out;
  }
  EvalResult evaluate_playhead(double prev_t) const {
    return evaluate_at(playhead_s_, prev_t);
  }
  // Keyframe markers in [t0,t1] global time, sorted by
  // (global_t, clip_id, channel) for stable drawing.
  std::vector<KeyMarker> keyframes_in_range(double t0,
                                            double t1) const {
    std::vector<KeyMarker> out;
    for (const PanelClip& c : clips_)
      for (const auto& [channel, keys] : c.clip.channels)
        for (const SeqKey& k : keys) {
          const double g = c.clip.start_s + k.t;
          if (g < t0 || g > t1) continue;
          out.push_back({c.id, c.track_id, channel, g, k.value});
        }
    std::sort(out.begin(), out.end(),
              [](const KeyMarker& a, const KeyMarker& b) {
                if (a.global_t != b.global_t)
                  return a.global_t < b.global_t;
                if (a.clip_id != b.clip_id)
                  return a.clip_id < b.clip_id;
                return a.channel < b.channel;
              });
    return out;
  }
  std::vector<EventMarker> events_in_range(double t0,
                                           double t1) const {
    std::vector<EventMarker> out;
    for (const PanelClip& c : clips_)
      for (const SeqEvent& ev : c.clip.events) {
        const double g = c.clip.start_s + ev.t;
        if (g < t0 || g > t1) continue;
        out.push_back({c.id, c.track_id, g, ev.duration_s, ev.id});
      }
    std::sort(out.begin(), out.end(),
              [](const EventMarker& a, const EventMarker& b) {
                if (a.global_t != b.global_t)
                  return a.global_t < b.global_t;
                if (a.clip_id != b.clip_id)
                  return a.clip_id < b.clip_id;
                return a.id < b.id;
              });
    return out;
  }

 private:
  PanelClip* find_clip_mut(std::uint64_t id) {
    for (PanelClip& c : clips_)
      if (c.id == id) return &c;
    return nullptr;
  }
  std::string check_clip_editable(const PanelClip& c) const {
    const PanelTrack* t = find_track(c.track_id);
    if (t && t->locked)
      return "SequencerPanelTrackLocked:id=" +
             std::to_string(c.track_id);
    return "";
  }
  std::string check_key(const SeqClip& clip,
                        const SeqKey& key) const {
    const double length = clip.end_s - clip.start_s;
    if (!std::isfinite(key.t) || key.t < 0.0 || key.t > length)
      return "SequencerPanelKeyTimeOutOfClip:t=" +
             std::to_string(key.t) + ":clip_length=" +
             std::to_string(length);
    if (!std::isfinite(key.value) ||
        !std::isfinite(key.in_tangent) ||
        !std::isfinite(key.out_tangent))
      return "SequencerPanelKeyValueNotFinite:t=" +
             std::to_string(key.t);
    return "";
  }
  // Clip shape the M10 evaluator assumes but never checks:
  // ordered finite keys inside the clip, events inside,
  // fades fitting the length.
  std::string check_clip(const SeqClip& clip) const {
    if (clip.name.empty()) return "SequencerPanelClipNameEmpty";
    if (!std::isfinite(clip.start_s) ||
        !std::isfinite(clip.end_s) || clip.start_s < 0.0 ||
        !(clip.end_s > clip.start_s) ||
        clip.end_s > duration_s_)
      return "SequencerPanelClipRangeInvalid:name=" + clip.name +
             ":start=" + std::to_string(clip.start_s) +
             ":end=" + std::to_string(clip.end_s) +
             ":duration=" + std::to_string(duration_s_);
    const double length = clip.end_s - clip.start_s;
    if (!std::isfinite(clip.fade_in_s) ||
        !std::isfinite(clip.fade_out_s) || clip.fade_in_s < 0.0 ||
        clip.fade_out_s < 0.0 ||
        clip.fade_in_s + clip.fade_out_s > length)
      return "SequencerPanelClipFadeInvalid:name=" + clip.name +
             ":fade_in=" + std::to_string(clip.fade_in_s) +
             ":fade_out=" + std::to_string(clip.fade_out_s) +
             ":length=" + std::to_string(length);
    for (const auto& [channel, keys] : clip.channels) {
      if (channel.empty())
        return "SequencerPanelChannelNameEmpty";
      double prev_t = -1.0;
      for (const SeqKey& k : keys) {
        const std::string kerr = check_key(clip, k);
        if (!kerr.empty()) return kerr;
        if (!(k.t > prev_t))
          return "SequencerPanelKeysNotOrdered:channel=" +
                 channel + ":t=" + std::to_string(k.t);
        prev_t = k.t;
      }
    }
    for (const SeqEvent& ev : clip.events) {
      if (ev.id.empty()) return "SequencerPanelEventIdEmpty";
      if (!std::isfinite(ev.t) || ev.t < 0.0 || ev.t > length ||
          !std::isfinite(ev.duration_s) || ev.duration_s < 0.0)
        return "SequencerPanelEventOutOfClip:id=" + ev.id +
               ":t=" + std::to_string(ev.t) +
               ":clip_length=" + std::to_string(length);
    }
    return "";
  }

  double duration_s_ = kDefaultDurationS;
  double fps_ = kDefaultFps;
  double playhead_s_ = 0.0;
  bool playing_ = false;
  bool loop_ = false;
  double rate_ = 1.0;
  bool has_range_ = false;
  double range_in_s_ = 0.0;
  double range_out_s_ = 0.0;
  std::vector<PanelTrack> tracks_;
  std::vector<PanelClip> clips_;
  std::uint64_t revision_ = 0;
};

inline std::string describe_panel(const SequencerPanel& p) {
  return "SequencerPanel tracks=" +
         std::to_string(p.tracks().size()) +
         " clips=" + std::to_string(p.clips().size()) +
         " duration=" + std::to_string(p.duration_s()) +
         " fps=" + std::to_string(p.fps()) +
         " playhead=" + std::to_string(p.playhead_s()) +
         " playing=" + (p.playing() ? "true" : "false") +
         " revision=" + std::to_string(p.revision()) +
         " real_window=NOT_VERIFIED"
         " real_playback=NOT_VERIFIED";
}

}  // namespace wf::editor::sequencer56
