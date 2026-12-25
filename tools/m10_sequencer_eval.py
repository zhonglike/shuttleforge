#!/usr/bin/env python3
"""M10+ Sequencer deterministic evaluation (2026-12-19, self-approval).

Software-side advance: keyframe tracks with easings plus clip
transition blending (previously deferred), evaluated purely from
(timeline, time) so offline capture frames are reproducible and
seekable in any order. Pure stdlib; no editor UI, no engine/GPU
integration. Status IMPLEMENTED (prototype) / NOT VERIFIED;
real GPU NOT_VERIFIED. Run with --self-test.
"""
import math, sys

EASINGS = {
    "linear": lambda t: t,
    "smooth": lambda t: t * t * (3.0 - 2.0 * t),
    "hold": lambda t: 0.0 if t < 1.0 else 1.0,
    "ease_in": lambda t: t * t,
    "ease_out": lambda t: 1.0 - (1.0 - t) * (1.0 - t),
    "ease_in_out": lambda t: (2.0 * t * t if t < 0.5
                              else 1.0 - 2.0 * (1.0 - t) * (1.0 - t)),
}

class SequencerError(Exception):
    def __init__(self, code, msg):
        super().__init__(f"{code}: {msg}"); self.code = code

class Track:
    """Sorted keyframes (time_s, value, easing-to-next), clamped ends."""
    def __init__(self, name, keyframes):
        if not keyframes:
            raise SequencerError("EMPTY_TRACK", name)
        kfs = sorted(keyframes, key=lambda k: k[0])
        for (t0, _, e0), (t1, _, _) in zip(kfs, kfs[1:]):
            if t1 <= t0:
                raise SequencerError("DUPLICATE_KEYFRAME_TIME", name)
            if e0 not in EASINGS:
                raise SequencerError("UNKNOWN_EASING", e0)
        if kfs[-1][2] not in EASINGS:
            raise SequencerError("UNKNOWN_EASING", kfs[-1][2])
        self.name, self.kfs = name, [(float(t), float(v), e)
                                     for t, v, e in kfs]

    def evaluate(self, time_s):
        if not math.isfinite(time_s):
            raise SequencerError("INVALID_TIME", repr(time_s))
        kfs = self.kfs
        if time_s <= kfs[0][0]:
            return kfs[0][1]
        if time_s >= kfs[-1][0]:
            return kfs[-1][1]
        for (t0, v0, easing), (t1, v1, _) in zip(kfs, kfs[1:]):
            if t0 <= time_s < t1:
                u = EASINGS[easing]((time_s - t0) / (t1 - t0))
                return v0 + (v1 - v0) * u
        raise AssertionError("unreachable")

class Clip:
    """A track placed on the timeline with fade in/out blending."""
    def __init__(self, track, start_s, duration_s,
                 fade_in_s=0.0, fade_out_s=0.0):
        if duration_s <= 0 or fade_in_s < 0 or fade_out_s < 0 \
                or fade_in_s + fade_out_s > duration_s:
            raise SequencerError("INVALID_CLIP", track.name)
        self.track, self.start = track, float(start_s)
        self.duration = float(duration_s)
        self.fade_in, self.fade_out = float(fade_in_s), float(fade_out_s)

    def weight(self, time_s):
        local = time_s - self.start
        if local < 0 or local > self.duration:
            return 0.0
        w = 1.0
        if self.fade_in > 0 and local < self.fade_in:
            w = min(w, EASINGS["smooth"](local / self.fade_in))
        tail = self.duration - local
        if self.fade_out > 0 and tail < self.fade_out:
            w = min(w, EASINGS["smooth"](tail / self.fade_out))
        return w

    def value(self, time_s):
        return self.track.evaluate(time_s - self.start)

def evaluate_timeline(clips, time_s):
    """Weighted blend of active clips; weights normalized so a
    crossfade never overshoots. No active clip -> named reject,
    never a silent default value."""
    active = [(c.weight(time_s), c.value(time_s)) for c in clips]
    active = [(w, v) for w, v in active if w > 0]
    if not active:
        raise SequencerError("NO_ACTIVE_CLIP", f"t={time_s}")
    total = sum(w for w, _ in active)
    return sum(w * v for w, v in active) / total

class Timeline:
    """Named multi-track timeline: each track is a clip list blended
    by evaluate_timeline. Markers are named time points (shot cuts,
    beats) queryable in a half-open range. Optional loop region
    wraps evaluation time deterministically. Pure function of
    (timeline, time): seek order never changes values, which is the
    offline-capture contract M9 relies on."""
    def __init__(self, tracks, markers=(), loop=None):
        if not tracks:
            raise SequencerError("EMPTY_TIMELINE", "no tracks")
        self.tracks = {}
        for name, clips in tracks.items():
            if not clips:
                raise SequencerError("EMPTY_TRACK_CLIPS", name)
            self.tracks[name] = list(clips)
        self.markers = []
        seen = set()
        for t, name in markers:
            if not math.isfinite(t) or t < 0:
                raise SequencerError("INVALID_MARKER_TIME", repr(t))
            if name in seen:
                raise SequencerError("DUPLICATE_MARKER", name)
            seen.add(name); self.markers.append((float(t), name))
        self.markers.sort()
        if loop is not None:
            start, end = loop
            if not (math.isfinite(start) and math.isfinite(end)
                    and 0 <= start < end):
                raise SequencerError("INVALID_LOOP", repr(loop))
            self.loop = (float(start), float(end))
        else:
            self.loop = None

    def _map_time(self, time_s):
        if not math.isfinite(time_s):
            raise SequencerError("INVALID_TIME", repr(time_s))
        if self.loop is None:
            return float(time_s)
        start, end = self.loop
        if time_s < start:
            return float(time_s)
        return start + (time_s - start) % (end - start)

    def evaluate(self, time_s):
        t = self._map_time(time_s)
        return {name: evaluate_timeline(clips, t)
                for name, clips in sorted(self.tracks.items())}

    def markers_between(self, t0, t1):
        """Markers in [t0, t1), timeline order. Loop not applied:
        markers address the authored timeline, not playback wraps."""
        if not (math.isfinite(t0) and math.isfinite(t1) and t0 <= t1):
            raise SequencerError("INVALID_RANGE", f"{t0}..{t1}")
        return [(t, n) for t, n in self.markers if t0 <= t < t1]

    def frame_plan(self, fps, duration_s, start_index=0):
        """Deterministic capture frame plan for M9: one entry per
        frame (index, time_s, values) at exact fps grid. Same plan
        feeds manifest building, so sequencer and capture can never
        disagree on frame times."""
        if not (isinstance(fps, (int, float)) and math.isfinite(fps)
                and fps > 0):
            raise SequencerError("INVALID_FPS", repr(fps))
        if not (math.isfinite(duration_s) and duration_s > 0):
            raise SequencerError("INVALID_DURATION", repr(duration_s))
        count = int(round(duration_s * fps))
        if count <= 0:
            raise SequencerError("INVALID_DURATION", repr(duration_s))
        return [{"index": start_index + i, "time_s": i / float(fps),
                 "values": self.evaluate(i / float(fps))}
                for i in range(count)]

def _self_test():
    cam = Track("cam_x", [(0.0, 0.0, "linear"), (2.0, 10.0, "hold"),
                          (4.0, 10.0, "smooth"), (6.0, 0.0, "linear")])
    assert cam.evaluate(-1) == 0.0 and cam.evaluate(99) == 0.0
    assert cam.evaluate(1.0) == 5.0 and cam.evaluate(3.0) == 10.0
    assert abs(cam.evaluate(5.0) - 5.0) < 1e-12
    a = Clip(Track("a", [(0, 0.0, "linear"), (4, 0.0, "linear")]),
             0.0, 4.0, fade_out_s=2.0)
    b = Clip(Track("b", [(0, 100.0, "linear"), (4, 100.0, "linear")]),
             2.0, 4.0, fade_in_s=2.0)
    assert evaluate_timeline([a, b], 0.0) == 0.0
    assert abs(evaluate_timeline([a, b], 3.0) - 50.0) < 1e-9
    assert evaluate_timeline([a, b], 6.0) == 100.0
    # determinism / seek order independence (offline capture contract)
    times = [i / 24.0 for i in range(145)]
    fwd = [evaluate_timeline([a, b], t) for t in times]
    rev = [evaluate_timeline([a, b], t) for t in reversed(times)]
    assert fwd == list(reversed(rev))
    def code(fn):
        try: fn(); return None
        except SequencerError as e: return e.code
    assert code(lambda: Track("x", [])) == "EMPTY_TRACK"
    assert code(lambda: Track("x", [(0, 1, "bogus")])) == "UNKNOWN_EASING"
    assert code(lambda: evaluate_timeline([a], 99.0)) == "NO_ACTIVE_CLIP"
    assert code(lambda: Clip(cam, 0, 1.0, fade_in_s=2.0)) == "INVALID_CLIP"
    # easings: endpoints exact, ease_in_out midpoint/symmetry
    for name, fn in EASINGS.items():
        assert fn(0.0) == 0.0 and fn(1.0) == 1.0, name
    assert EASINGS["ease_in_out"](0.5) == 0.5
    assert EASINGS["ease_in"](0.5) < 0.5 < EASINGS["ease_out"](0.5)
    # multi-track timeline + markers + loop wrap + frame plan
    tl = Timeline(
        {"cam_x": [a, b],
         "exposure": [Clip(Track("ev", [(0, 0.4, "ease_in_out"),
                                        (6, 1.0, "linear")]), 0.0, 6.0)]},
        markers=[(0.0, "shot_a"), (3.0, "cut"), (6.0, "end")],
        loop=(0.0, 6.0))
    v = tl.evaluate(3.0)
    assert abs(v["cam_x"] - 50.0) < 1e-9 and 0.4 < v["exposure"] < 1.0
    assert tl.evaluate(9.0) == tl.evaluate(3.0)  # loop wrap exact
    assert tl.markers_between(0.0, 6.0) == [(0.0, "shot_a"), (3.0, "cut")]
    assert tl.markers_between(6.0, 6.0) == []
    plan = tl.frame_plan(fps=24, duration_s=6.0)
    assert len(plan) == 144 and plan[0]["index"] == 0
    assert plan[72]["time_s"] == 3.0
    assert abs(plan[72]["values"]["cam_x"] - 50.0) < 1e-9
    # frame plan determinism under reversed re-evaluation (seek)
    assert [p["values"] for p in plan] == \
        [tl.evaluate(p["time_s"]) for p in plan]
    assert code(lambda: Timeline({})) == "EMPTY_TIMELINE"
    assert code(lambda: Timeline({"x": [a]}, markers=[(1, "m"), (2, "m")])) \
        == "DUPLICATE_MARKER"
    assert code(lambda: Timeline({"x": [a]}, loop=(2.0, 2.0))) == "INVALID_LOOP"
    assert code(lambda: tl.frame_plan(0, 6.0)) == "INVALID_FPS"
    print("M10_SEQUENCER_EVAL SELF-TEST ALL OK (145-frame seek "
          "determinism, crossfade midpoint 50.0, multi-track/markers/"
          "loop/144-frame capture plan, 8 named rejects; "
          "no GPU/editor, NOT VERIFIED)")

if __name__ == "__main__":
    if "--self-test" in sys.argv:
        _self_test()
    else:
        print(__doc__)
