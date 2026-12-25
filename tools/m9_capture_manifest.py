#!/usr/bin/env python3
"""M9 capture manifest builder/verifier (2026-12-19, self-approval).

Software-side advance for Photo Mode + Cinematic Capture: a frame
manifest (index/time/sha256/size) that makes gaps, duplicates,
reordering and tampering detectable by name before encode/resume.
Pure stdlib, no renderer/GPU/codec: frames are caller-supplied
bytes (CPU reference or future RHI readback). Status IMPLEMENTED
(prototype) / NOT VERIFIED; hardware encode OPEN, real GPU
NOT_VERIFIED. Run with --self-test.
"""
import hashlib, json, math, sys

class ManifestError(Exception):
    """Named manifest violation; code is machine-readable."""
    def __init__(self, code, msg):
        super().__init__(f"{code}: {msg}"); self.code = code

def build_manifest(frames, fps):
    """frames: iterable of (index, time_s, bytes). Returns dict."""
    if not (isinstance(fps, (int, float)) and math.isfinite(fps) and fps > 0):
        raise ManifestError("INVALID_FPS", repr(fps))
    entries, seen, prev_t = [], set(), None
    for index, time_s, data in frames:
        if not isinstance(index, int) or index < 0:
            raise ManifestError("INVALID_INDEX", repr(index))
        if index in seen:
            raise ManifestError("DUPLICATE_INDEX", str(index))
        if not math.isfinite(time_s) or time_s < 0:
            raise ManifestError("INVALID_TIME", repr(time_s))
        if prev_t is not None and time_s <= prev_t:
            raise ManifestError("TIME_NOT_MONOTONIC",
                                f"{time_s} <= {prev_t}")
        seen.add(index); prev_t = time_s
        entries.append({"index": index, "time_s": float(time_s),
                        "size": len(data),
                        "sha256": hashlib.sha256(data).hexdigest()})
    entries.sort(key=lambda e: e["index"])
    idx = [e["index"] for e in entries]
    if idx != list(range(idx[0], idx[0] + len(idx))) if idx else False:
        raise ManifestError("INDEX_GAP", str(idx[:8]))
    return {"format": "wf-m9-capture-manifest", "version": 1,
            "fps": float(fps), "frame_count": len(entries),
            "frames": entries}

def verify_manifest(manifest, frames_by_index):
    """Re-hash caller frames against manifest; named reject on drift.
    Returns verified count. Missing/extra frames are violations,
    never silently skipped (resume must not encode a hole)."""
    if manifest.get("format") != "wf-m9-capture-manifest":
        raise ManifestError("BAD_FORMAT", str(manifest.get("format")))
    want = {e["index"]: e for e in manifest["frames"]}
    if set(frames_by_index) != set(want):
        raise ManifestError(
            "FRAME_SET_MISMATCH",
            f"missing={sorted(set(want)-set(frames_by_index))[:5]} "
            f"extra={sorted(set(frames_by_index)-set(want))[:5]}")
    for index, entry in want.items():
        data = frames_by_index[index]
        if len(data) != entry["size"] or \
                hashlib.sha256(data).hexdigest() != entry["sha256"]:
            raise ManifestError("FRAME_HASH_MISMATCH", str(index))
    return len(want)

def manifest_digest(manifest):
    """SHA-256 over canonical manifest JSON (sorted keys, frames in
    index order). Stored beside the manifest on disk so a torn or
    edited resume file is detected before any frame is trusted."""
    canon = json.dumps(manifest, sort_keys=True,
                       separators=(",", ":")).encode()
    return hashlib.sha256(canon).hexdigest()

def validate_manifest(manifest):
    """Structural validation of a loaded manifest dict; named reject
    on any drift. Returns frame count. Never repairs silently."""
    if not isinstance(manifest, dict) or \
            manifest.get("format") != "wf-m9-capture-manifest":
        raise ManifestError("BAD_FORMAT", str(type(manifest)))
    if manifest.get("version") != 1:
        raise ManifestError("BAD_VERSION", str(manifest.get("version")))
    fps = manifest.get("fps")
    if not (isinstance(fps, (int, float)) and math.isfinite(fps) and fps > 0):
        raise ManifestError("INVALID_FPS", repr(fps))
    frames = manifest.get("frames")
    if not isinstance(frames, list) or \
            manifest.get("frame_count") != len(frames):
        raise ManifestError("FRAME_COUNT_MISMATCH",
                            f"{manifest.get('frame_count')} vs "
                            f"{len(frames) if isinstance(frames, list) else 'n/a'}")
    prev_idx, prev_t = None, None
    for e in frames:
        if not isinstance(e, dict) or set(e) != {"index", "time_s",
                                                 "size", "sha256"}:
            raise ManifestError("BAD_ENTRY", str(e)[:80])
        if prev_idx is not None and e["index"] != prev_idx + 1:
            raise ManifestError("INDEX_GAP", str(e["index"]))
        if prev_t is not None and not e["time_s"] > prev_t:
            raise ManifestError("TIME_NOT_MONOTONIC", str(e["time_s"]))
        if not isinstance(e["size"], int) or e["size"] < 0 or \
                not isinstance(e["sha256"], str) or len(e["sha256"]) != 64:
            raise ManifestError("BAD_ENTRY", str(e)[:80])
        prev_idx, prev_t = e["index"], e["time_s"]
    if "encode_plan" in manifest:
        validate_encode_plan(manifest)
    return len(frames)

def save_manifest(manifest, path):
    """Write manifest + digest sidecar atomically-ish (tmp + rename
    via os.replace) so a crash mid-write keeps the old resume state."""
    import os
    validate_manifest(manifest)
    payload = {"manifest": manifest, "digest": manifest_digest(manifest)}
    tmp = f"{path}.tmp"
    with open(tmp, "w", encoding="utf-8") as f:
        json.dump(payload, f, sort_keys=True)
        f.flush(); os.fsync(f.fileno())
    os.replace(tmp, path)
    return payload["digest"]

def load_manifest(path):
    """Load and fully validate a saved manifest; digest mismatch or
    structural drift is a named reject, never a partial trust."""
    with open(path, encoding="utf-8") as f:
        payload = json.load(f)
    if not isinstance(payload, dict) or set(payload) != {"manifest", "digest"}:
        raise ManifestError("BAD_FORMAT", "payload keys")
    if manifest_digest(payload["manifest"]) != payload["digest"]:
        raise ManifestError("DIGEST_MISMATCH", path)
    validate_manifest(payload["manifest"])
    return payload["manifest"]

def resume_plan(manifest, frames_by_index):
    """Classify on-disk frames against the manifest for capture
    resume: verified (keep), missing/corrupt (recapture), extra
    (ignore-but-report). Deterministic sorted lists; encode may
    only start when recapture is empty."""
    validate_manifest(manifest)
    want = {e["index"]: e for e in manifest["frames"]}
    verified, missing, corrupt = [], [], []
    for index in sorted(want):
        data = frames_by_index.get(index)
        if data is None:
            missing.append(index)
        elif len(data) != want[index]["size"] or \
                hashlib.sha256(data).hexdigest() != want[index]["sha256"]:
            corrupt.append(index)
        else:
            verified.append(index)
    extra = sorted(set(frames_by_index) - set(want))
    return {"verified": verified, "missing": missing,
            "corrupt": corrupt, "extra": extra,
            "recapture": sorted(missing + corrupt),
            "encode_ready": not missing and not corrupt}

# --- encode plan embedding (2026-12-25, M9 second cut) ---
# Schema mirrors wf::milestone::encode_plan_to_json in
# include/weftforge/render/m8_m11_advance2.h exactly,
# including the plan_digest algorithm, so a plan embedded
# by C++ validates here and vice versa. The manifest
# digest sidecar covers the whole manifest; plan_digest
# additionally binds plan fields when handled bare.
_MASK64 = (1 << 64) - 1

def _hash_mix64(x):
    x = (x + 0x9E3779B97F4A7C15) & _MASK64
    x = ((x ^ (x >> 30)) * 0xBF58476D1CE4E5B9) & _MASK64
    # NOTE: multiplier mirrors C++ hash_mix64 exactly
    # (0x...11EF, one digit off textbook splitmix EB);
    # cross-language digest equality depends on it.
    x = ((x ^ (x >> 27)) * 0x94D049BB133111EF) & _MASK64
    return x ^ (x >> 31)

def encode_plan_digest(plan):
    """Same canonical digest as C++ encode_plan_digest."""
    h = 1469598103934665603
    def mix(v):
        nonlocal h
        h = _hash_mix64(h ^ (v & _MASK64))
    mix(plan["gop_frames"])
    mix(round(plan["fps"] * 1000.0))
    mix(len(plan["frames"]))
    mix(plan["total_video_bits"])
    mix(plan["audio_packets"])
    kind_code = {"I": 0, "P": 1, "B": 2}
    for f in plan["frames"]:
        mix(f["index"]); mix(kind_code[f["kind"]]); mix(f["gop"])
        mix(f["bits"]); mix(int(f["chain"], 16))
    return "%016x" % h

def validate_encode_plan(manifest):
    """Validate manifest["encode_plan"] against the manifest
    frame count and the planner's structural rules. Named
    rejects mirror the C++ parser: PLAN_BAD_FORMAT,
    PLAN_FRAME_COUNT_MISMATCH, PLAN_STRUCTURE_INVALID,
    PLAN_BITS_MISMATCH, PLAN_DIGEST_MISMATCH (tampered)."""
    plan = manifest.get("encode_plan")
    if not isinstance(plan, dict) or \
            plan.get("format") != "wf-m9-encode-plan" or \
            plan.get("version") != 1:
        raise ManifestError("PLAN_BAD_FORMAT", str(type(plan)))
    gop = plan.get("gop_frames"); fps = plan.get("fps")
    if not isinstance(gop, int) or gop <= 0 or \
            not isinstance(fps, (int, float)) or not fps > 0 or \
            not isinstance(plan.get("total_video_bits"), int) or \
            not isinstance(plan.get("audio_packets"), int) or \
            plan["audio_packets"] < 0 or \
            not isinstance(plan.get("frames"), list):
        raise ManifestError("PLAN_BAD_FORMAT", "plan fields")
    if plan.get("frame_count") != manifest.get("frame_count") or \
            len(plan["frames"]) != manifest.get("frame_count"):
        raise ManifestError(
            "PLAN_FRAME_COUNT_MISMATCH",
            f"{plan.get('frame_count')} vs {manifest.get('frame_count')}")
    bits_sum = 0
    for expect, f in enumerate(plan["frames"]):
        if not isinstance(f, dict) or \
                set(f) != {"index", "kind", "gop", "bits", "chain"}:
            raise ManifestError("PLAN_STRUCTURE_INVALID", str(f)[:80])
        want_kind = "I" if expect % gop == 0 else \
            ("P" if expect % 4 == 0 else "B")
        if f["index"] != expect or f["gop"] != expect // gop or \
                f["kind"] != want_kind or \
                not isinstance(f["bits"], int) or f["bits"] < 0 or \
                not isinstance(f["chain"], str) or len(f["chain"]) != 16:
            raise ManifestError("PLAN_STRUCTURE_INVALID", str(expect))
        try:
            int(f["chain"], 16)
        except ValueError:
            raise ManifestError("PLAN_STRUCTURE_INVALID", "chain hex")
        bits_sum += f["bits"]
    if bits_sum != plan["total_video_bits"]:
        raise ManifestError("PLAN_BITS_MISMATCH",
                            f"{bits_sum} vs {plan['total_video_bits']}")
    if plan.get("plan_digest") != encode_plan_digest(plan):
        raise ManifestError("PLAN_DIGEST_MISMATCH", "tampered plan")
    return plan

def attach_encode_plan(manifest, plan):
    """Return a copy of manifest with a validated encode
    plan embedded. Refuses a second plan (PLAN_ALREADY_
    EMBEDDED) instead of silently replacing the plan a
    resume may already be running against."""
    if "encode_plan" in manifest:
        raise ManifestError("PLAN_ALREADY_EMBEDDED", "manifest")
    out = json.loads(json.dumps(manifest))
    out["encode_plan"] = json.loads(json.dumps(plan))
    validate_manifest(out)  # includes validate_encode_plan
    return out

def resume_encode_plan(manifest, frames_by_index):
    """Resume classification against the embedded plan:
    verified/missing/corrupt from frame hashing, expanded
    to whole GOPs (a hole redoes its GOP from the
    keyframe). encode_ready only when nothing re-encodes."""
    if "encode_plan" not in manifest:
        raise ManifestError("PLAN_MISSING", "manifest")
    plan = validate_encode_plan(manifest)
    base = resume_plan(manifest, frames_by_index)
    gop = plan["gop_frames"]
    verified = set(base["verified"])
    touched = sorted({f["gop"] for f in plan["frames"]
                      if f["index"] not in verified})
    redo = [f["index"] for f in plan["frames"] if f["gop"] in touched]
    redo_set = set(redo)
    return {"encoded_verified": sorted(verified - redo_set),
            "missing": base["missing"], "corrupt": base["corrupt"],
            "extra": base["extra"], "gops_touched": touched,
            "frames_to_encode": redo,
            "encode_ready": not redo}

def _self_test():
    frames = [(i, i / 24.0, bytes([i]) * 64) for i in range(48)]
    m = build_manifest(frames, fps=24)
    assert m["frame_count"] == 48
    assert verify_manifest(m, {i: d for i, _, d in frames}) == 48
    json.dumps(m)  # serializable for on-disk resume state
    def code(fn):
        try: fn(); return None
        except ManifestError as e: return e.code
    assert code(lambda: build_manifest(frames[:2] + frames[3:], 24)) \
        == "INDEX_GAP"
    assert code(lambda: build_manifest(frames + [frames[0]], 24)) \
        == "DUPLICATE_INDEX"
    assert code(lambda: build_manifest(
        [(0, 1.0, b"x"), (1, 0.5, b"y")], 24)) == "TIME_NOT_MONOTONIC"
    assert code(lambda: build_manifest(frames, 0)) == "INVALID_FPS"
    tampered = {i: d for i, _, d in frames}; tampered[10] = b"z" * 64
    assert code(lambda: verify_manifest(m, tampered)) \
        == "FRAME_HASH_MISMATCH"
    del tampered[10]
    assert code(lambda: verify_manifest(m, tampered)) \
        == "FRAME_SET_MISMATCH"
    # resume plan: 3 missing, 1 corrupt, 1 extra -> recapture exact
    partial = {i: d for i, _, d in frames if i not in (5, 6, 47)}
    partial[10] = b"z" * 64; partial[999] = b"extra"
    plan = resume_plan(m, partial)
    assert plan["missing"] == [5, 6, 47] and plan["corrupt"] == [10]
    assert plan["extra"] == [999] and plan["recapture"] == [5, 6, 10, 47]
    assert not plan["encode_ready"] and len(plan["verified"]) == 44
    full = resume_plan(m, {i: d for i, _, d in frames})
    assert full["encode_ready"] and full["recapture"] == []
    # save/load roundtrip + digest tamper + structural drift rejects
    import os, tempfile
    with tempfile.TemporaryDirectory() as td:
        p = os.path.join(td, "manifest.json")
        save_manifest(m, p)
        assert load_manifest(p) == m
        raw = json.load(open(p)); raw["manifest"]["fps"] = 30.0
        json.dump(raw, open(p, "w"))
        assert code(lambda: load_manifest(p)) == "DIGEST_MISMATCH"
    bad = json.loads(json.dumps(m)); bad["frame_count"] = 47
    assert code(lambda: validate_manifest(bad)) == "FRAME_COUNT_MISMATCH"
    bad2 = json.loads(json.dumps(m)); bad2["frames"][3]["index"] = 99
    assert code(lambda: validate_manifest(bad2)) == "INDEX_GAP"
    # encode plan embedding: build a planner-shaped plan,
    # attach, save/load roundtrip, tamper named rejects,
    # GOP-expanded resume (missing 5 + corrupt 30 -> GOPs
    # 0 and 1 of 24 -> all 48 re-encode; verified kept 0)
    def make_plan(n=48, gop=24):
        frames_p, chain = [], 1469598103934665603
        for i in range(n):
            kind = "I" if i % gop == 0 else ("P" if i % 4 == 0 else "B")
            chain = _hash_mix64(chain ^ (i + 1))
            frames_p.append({"index": i, "kind": kind, "gop": i // gop,
                             "bits": 1000 * (6 if kind == "I" else
                                             2 if kind == "P" else 1),
                             "chain": "%016x" % chain})
        plan = {"format": "wf-m9-encode-plan", "version": 1,
                "gop_frames": gop, "fps": 24.0, "frame_count": n,
                "total_video_bits": sum(f["bits"] for f in frames_p),
                "audio_packets": 94, "frames": frames_p}
        plan["plan_digest"] = encode_plan_digest(plan)
        return plan
    m_plan = attach_encode_plan(m, make_plan())
    assert validate_encode_plan(m_plan)["frame_count"] == 48
    assert code(lambda: attach_encode_plan(m_plan, make_plan())) \
        == "PLAN_ALREADY_EMBEDDED"
    with tempfile.TemporaryDirectory() as td:
        p = os.path.join(td, "manifest_plan.json")
        save_manifest(m_plan, p)
        assert load_manifest(p) == m_plan
    tampered_plan = json.loads(json.dumps(m_plan))
    tampered_plan["encode_plan"]["frames"][3]["bits"] += 8
    assert code(lambda: validate_encode_plan(tampered_plan)) \
        == "PLAN_BITS_MISMATCH"
    tampered_plan = json.loads(json.dumps(m_plan))
    c0 = tampered_plan["encode_plan"]["frames"][3]["chain"]
    tampered_plan["encode_plan"]["frames"][3]["chain"] = \
        ("0" if c0[0] != "0" else "1") + c0[1:]
    assert code(lambda: validate_encode_plan(tampered_plan)) \
        == "PLAN_DIGEST_MISMATCH"
    tampered_plan = json.loads(json.dumps(m_plan))
    tampered_plan["encode_plan"]["frames"][24]["kind"] = "B"
    assert code(lambda: validate_encode_plan(tampered_plan)) \
        == "PLAN_STRUCTURE_INVALID"
    partial2 = {i: d for i, _, d in frames if i != 5}
    partial2[30] = b"z" * 64
    rp = resume_encode_plan(m_plan, partial2)
    assert rp["missing"] == [5] and rp["corrupt"] == [30]
    assert rp["gops_touched"] == [0, 1]
    assert rp["frames_to_encode"] == list(range(48))
    assert rp["encoded_verified"] == [] and not rp["encode_ready"]
    rp_full = resume_encode_plan(m_plan, {i: d for i, _, d in frames})
    assert rp_full["encode_ready"] and rp_full["frames_to_encode"] == []
    assert len(rp_full["encoded_verified"]) == 48
    assert code(lambda: resume_encode_plan(m, {})) == "PLAN_MISSING"
    print("M9_CAPTURE_MANIFEST SELF-TEST ALL OK (48 frames, "
          "6+3 named rejects, resume plan + save/load digest, "
          "encode-plan embed/tamper/GOP-resume; "
          "no GPU/codec, NOT VERIFIED)")

if __name__ == "__main__":
    if "--self-test" in sys.argv:
        _self_test()
    else:
        print(__doc__)
