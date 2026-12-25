#!/usr/bin/env python3
"""M8 minimal-integration PREPARATION adapter (isolated, DRAFT).

GPT 2026-12-16 04:42 PASS WITH CONDITIONS (BACKEND-06):
C1-C4 FROZEN 1.0.0, C5 thread sub-item CLOSED / adapter
CONFORMANT, C6 Windows probe ACCEPTED / embed NOT COVERED,
overall CANDIDATE (merge to main waits for B50). Software
device-loss simulation below; real hardware NOT COVERED. This module is a CPU-reference
preparation harness exercising the contract surface against
the sky/ocean prototypes plus the frozen LUT-BR-1.0.0 table
when use_lut is set. It does NOT touch the formal RHI
architecture, is NOT merged to mainline, real GPU NOT
VERIFIED. Injected clock only.

Threading protocol (C5 software layer, BATCH-05): every
state check + transition is atomic under a lock; there is no
check-then-act outside a lock.
  lock order (never reversed):
    adapter RLock -> ledger RLock
    adapter RLock -> job lock -> generation-token lock
    job lock -> generation-token lock   (result stale check;
      job.result NEVER takes the adapter lock, it reads the
      generation token's valid flag instead)
  AsyncJob terminal transitions hold the job lock; the owner
  registry-prune callback runs AFTER the job lock is released
  (adapter lock only), so no job->adapter lock edge exists.
  ResourceLedger create/release/rollback hold the ledger
  lock for the whole ownership transfer (unique owner).
"""
import math
import os
import struct
import sys
try:
    import hashlib
    hashlib.sha256(b"probe").hexdigest()
except Exception:                        # embed stub raises
    hashlib = None
try:
    import threading
    THREADING_AVAILABLE = True
except ImportError:                      # embed subset
    # Single-thread embed runtime: locks degrade to no-ops and
    # C5 race semantics are NOT COVERED there (named in
    # describe()); never claim thread-safety from this path.
    THREADING_AVAILABLE = False

    class _DummyLock:
        def __enter__(self):
            return self

        def __exit__(self, *exc):
            return False

        def acquire(self, *a, **k):
            return True

        def release(self):
            pass

    class _DummyCondition(_DummyLock):
        def __init__(self, lock=None):
            pass

        def wait(self, timeout=None):
            return False

        def wait_for(self, predicate, timeout=None):
            # BACKEND-06 embed sim finding: single-thread
            # runtime, predicate is already decidable.
            return bool(predicate())

        def notify_all(self):
            pass

        def notify(self, n=1):
            pass

    class _ThreadingStub:
        Lock = _DummyLock
        RLock = _DummyLock
        Condition = _DummyCondition

    threading = _ThreadingStub()

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..",
                                "m8_ocean_atmosphere_prototype"))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..",
                                "m8_sky_prototype"))
from ocean_atmosphere import (atmosphere_transmittance,  # noqa: E402
                              gerstner_waves, ocean_shade_reference)
from sky_prototype import sky_radiance_approx, solar_position  # noqa: E402

# Frozen LUT identity (docs/design/LUT_BR_1_0_0_FROZEN_MANIFEST.md).
LUT_ID = "LUT-BR-1.0.0"
LUT_TABLE_F64_SHA256 = ("f5fbaf46b05fccdaa9cdf8f6aadbeb763f8944"
                        "ea818d39a0e843d60beec27477")
LUT_MEMORY_BYTES = 888300
LUT_DOMAIN = {"sun_elev_deg": (-2.0, 60.0),
              "view_elev_deg": (0.0, 90.0),
              "azimuth_diff_deg": (0.0, 180.0)}
CONTRACT_STATUS = ("C1-C4_FROZEN_1.0.0;OVERALL_CANDIDATE;"
                   "C5_THREAD_CLOSED;"
                   "C5_DEVICE_LOST_SOFTWARE_SIM_REAL_NOT_COVERED;"
                   "C6_WINDOWS_ACCEPTED_EMBED_NOT_COVERED")
# Dual-gate policy reference (C4.4, frozen text): a sample
# passes iff abs_err <= 1e-3 OR (ref_max >= 0.01 AND
# rel_err <= 3%); below the near-zero floor the abs leg is
# the sole criterion. Evidence 0/7100 is bound in the frozen
# manifest; the adapter exposes the policy, it does not
# re-run the validation sets per render.
DUAL_GATE = {"abs_gate": 1.0e-3, "rel_gate": 0.03,
             "rel_ref_floor": 0.01,
             "rule": "abs<=1e-3 OR (ref_max>=0.01 AND "
                     "rel<=3%); near-zero abs leg only",
             "evidence": "LUT-BR-1.0.0 0/7100 (frozen "
                         "manifest, seeds 20261219+20261220)"}
TERMINAL_JOB_STATES = ("completed", "cancelled", "failed")
REGISTRY_KEEP_TERMINAL = 8   # recent terminal jobs stay readable


def dual_gate_pass(ref, got):
    """C4.4 dual-gate evaluation for one sample (policy ref)."""
    abs_err = max(abs(g - r) for g, r in zip(got, ref))
    ref_max = max(ref)
    rel_err = abs_err / ref_max if ref_max > 0 else float("inf")
    ok = abs_err <= DUAL_GATE["abs_gate"] or (
        ref_max >= DUAL_GATE["rel_ref_floor"]
        and rel_err <= DUAL_GATE["rel_gate"])
    return {"pass": bool(ok), "abs_err": abs_err,
            "rel_err": rel_err, "ref_max": ref_max,
            "near_zero": ref_max < DUAL_GATE["rel_ref_floor"]}


class M8AdapterError(Exception):
    """Named adapter error; code mirrors future engine error codes."""
    def __init__(self, code, message):
        super().__init__(f"{code}: {message}")
        self.code = code


# Dependency graph, frozen for prep review. Edge A->B = A depends
# on B. One-way minimal: scene/gameplay -> adapter -> prototypes;
# adapter never depends on editor/M9/M10 (GPT principle).
DEPENDENCY_GRAPH = {
    "scene_asset_wave_params": [],
    "m8_adapter": ["sky_prototype", "ocean_prototype",
                   "scene_asset_wave_params"],
    "sky_prototype": [],
    "ocean_prototype": [],
    "frame_graph_pass_draft": ["m8_adapter", "rhi_resource_lifecycle"],
    "rhi_resource_lifecycle": [],
    "m9_capture_consumer": ["m8_adapter"],   # consumer only, no cycle
    "gameplay_height_query_flagged": ["m8_adapter"],
}


def check_dependency_graph(graph=None):
    """Return (ok, cycle_path_or_None). DFS cycle detection."""
    graph = DEPENDENCY_GRAPH if graph is None else graph
    WHITE, GRAY, BLACK = 0, 1, 2
    color = {n: WHITE for n in graph}
    stack = []

    def visit(node):
        color[node] = GRAY
        stack.append(node)
        for dep in graph.get(node, []):
            if dep not in color:
                return [node, dep, "<unknown>"]
            if color[dep] == GRAY:
                return stack[stack.index(dep):] + [dep]
            if color[dep] == WHITE:
                found = visit(dep)
                if found:
                    return found
        stack.pop()
        color[node] = BLACK
        return None

    for node in graph:
        if color[node] == WHITE:
            found = visit(node)
            if found:
                return False, found
    return True, None


class _Resource:
    __slots__ = ("name", "kind", "released")
    def __init__(self, name, kind):
        self.name, self.kind, self.released = name, kind, False


class ResourceLedger:
    """Ownership/rollback harness standing in for RHI lifecycle.

    create() registers ownership exactly once; release() is
    idempotent per resource but double-release is counted and
    named (contract forbids double-free; harness proves the
    adapter never triggers it). rollback() releases in reverse
    creation order. Factory injection simulates RHI failure.
    BATCH-05: create/release/rollback are atomic under the
    ledger lock (unique ownership transfer; the pre-fix
    check-then-act double-released 2/3000 under real threads).
    """
    def __init__(self, factory=None):
        self._factory = factory or (lambda name, kind: _Resource(name, kind))
        self._owned = []            # identity-owned, creation order
        self._released_ids = set()  # ids this ledger released
        self.double_release_count = 0
        self.release_order = []
        self._lock = threading.RLock()

    def create(self, name, kind):
        with self._lock:
            res = self._factory(name, kind)  # may raise: not owned
            # REV-04: factory aliasing an owned/released object
            # is a named rejection; nothing extra is registered.
            if any(res is o for o in self._owned) \
                    or id(res) in self._released_ids \
                    or getattr(res, "released", False):
                raise M8AdapterError("RESOURCE_ALIAS",
                                     f"factory returned aliased {name}")
            self._owned.append(res)
            return res

    def release(self, res):
        with self._lock:
            # REV-04: foreign objects never marked/released here.
            if not any(res is o for o in self._owned):
                if id(res) in self._released_ids:
                    self.double_release_count += 1
                    raise M8AdapterError("DOUBLE_RELEASE", res.name)
                raise M8AdapterError(
                    "FOREIGN_RESOURCE",
                    f"not owned by this ledger: {res.name}")
            res.released = True
            self._released_ids.add(id(res))
            self.release_order.append(res.name)
            self._owned = [o for o in self._owned if o is not res]

    def rollback_all(self):
        # REV-04: release every owned resource even if one
        # fails; errors collected and reported after, zero
        # residue from the entries that did release. Calls
        # self.release so injected failing releases are seen.
        with self._lock:
            errors = []
            for res in reversed(list(self._owned)):
                try:
                    self.release(res)
                except M8AdapterError as exc:
                    errors.append(exc.code)
            if errors:
                raise M8AdapterError("ROLLBACK_INCOMPLETE",
                                     ",".join(errors))

    @property
    def live_count(self):
        with self._lock:
            return len(self._owned)


class _GenerationToken:
    """Validity flag for one adapter generation. Invalidated
    atomically at teardown; AsyncJob.result reads it under
    the token lock WITHOUT taking the adapter lock (lock
    order job -> token, never adapter)."""
    def __init__(self, generation):
        self.generation = generation
        self._valid = True
        self._lock = threading.Lock()

    def invalidate(self):
        with self._lock:
            self._valid = False

    def is_valid(self):
        with self._lock:
            return self._valid


class AsyncJob:
    """Async cancel/complete contract harness, thread-safe.

    States: pending -> running -> completed | cancelled |
    failed. Exactly one terminal transition wins: every
    transition is check-and-set under the job lock (pre-fix
    check-then-act is the C5 race root cause). cancel()
    before completion wins; complete() after cancel is a
    named error; result() before completion is a named
    error; result() from an invalidated generation raises
    STALE_GENERATION via the generation token.
    """
    def __init__(self, name, generation=0, owner=None, token=None):
        self.name = name
        self.state = "pending"
        self._result = None
        self.generation = generation   # REV-02 generation tag
        self._owner = owner            # adapter (prune callback)
        self._token = token            # generation validity
        self.failure_code = None
        self._cond = threading.Condition(threading.Lock())

    def _transition(self, allowed, new_state, apply=None,
                    errors=None):
        """Atomic check-and-set. Returns True iff this call
        performed the transition. Owner prune callback runs
        after the job lock is released."""
        notify = False
        with self._cond:
            if self.state not in allowed:
                code, msg = (errors or {}).get(
                    self.state,
                    ("ASYNC_STATE",
                     f"{new_state} from {self.state}"))
                raise M8AdapterError(code, msg)
            if apply is not None:
                apply()
            self.state = new_state
            self._cond.notify_all()
            notify = new_state in TERMINAL_JOB_STATES
        if notify and self._owner is not None:
            self._owner._on_job_terminal(self)
        return True

    def begin(self):
        self._transition(("pending",), "running")

    def complete(self, result):
        def apply():
            self._result = result
        self._transition(
            ("running",), "completed", apply,
            errors={"cancelled": ("ASYNC_CANCELLED",
                                  "complete after cancel rejected")})

    def cancel(self):
        # Repeated cancel is a state hold (no error cascade);
        # cancel after completed/failed is a named error, so
        # a cancel/complete race has exactly one winner.
        with self._cond:
            if self.state == "cancelled":
                return False
        return self._transition(("pending", "running"),
                                "cancelled")

    def fail(self, code):
        # BACKEND-06: pending jobs also fail named (device
        # loss hits queued work, not only running work);
        # terminal jobs keep their single terminal state.
        def apply():
            self.failure_code = code
            self._result = code
        self._transition(("pending", "running"), "failed", apply)

    def wait_terminal(self, timeout=None):
        """Await/resolve step: block until terminal (or
        timeout); returns the state observed."""
        with self._cond:
            self._cond.wait_for(
                lambda: self.state in TERMINAL_JOB_STATES,
                timeout=timeout)
            return self.state

    def result(self):
        with self._cond:
            # REV-02: a job whose generation token was
            # invalidated (teardown/re-init) is never readable.
            if self._token is not None \
                    and not self._token.is_valid():
                raise M8AdapterError(
                    "STALE_GENERATION",
                    f"job gen {self.generation} invalidated")
            if self._owner is not None and self._token is None \
                    and self._owner.generation != self.generation:
                raise M8AdapterError(
                    "STALE_GENERATION",
                    f"job gen {self.generation} != current "
                    f"{self._owner.generation}")
            if self.state == "failed":
                raise M8AdapterError("ASYNC_FAILED",
                                     str(self.failure_code))
            if self.state != "completed":
                raise M8AdapterError("ASYNC_NOT_READY", self.state)
            return self._result


# ---- frozen LUT-BR-1.0.0 binding (built once per process,
# identity-verified by f64 table hash; the verified table is
# immutable and shared, never silently substituted) ----
_LUT_CACHE = None
_LUT_CACHE_LOCK = threading.Lock()


def _build_frozen_lut():
    """Build B+R table (Lut3DAxes + SUNS/VIEWS/REPAIR_AZS)
    and recompute its f64 table SHA256 exactly as
    lut_frozen_verify.py does (az/sun/view/RGB, '<3d')."""
    global _LUT_CACHE
    with _LUT_CACHE_LOCK:
        if _LUT_CACHE is None:
            try:
                from lut_residual_fix import (REPAIR_AZS, SUNS,
                                              VIEWS, Lut3DAxes)
                lut = Lut3DAxes(SUNS, VIEWS, REPAIR_AZS)
            except Exception as exc:
                # BACKEND-06 embed sim finding: the frozen
                # build chain imports hashlib unguarded
                # (lut_combined_review, a hashed frozen file
                # that must not be edited). In an embed subset
                # without hashlib the table cannot even build:
                # named fallback, never a crash, never a
                # silently trusted table.
                _LUT_CACHE = (None, None,
                              "%s: %s" % (type(exc).__name__, exc))
                return _LUT_CACHE
            if hashlib is None:
                # Embed: identity cannot be verified here;
                # caller falls back named, never trusts it.
                _LUT_CACHE = (lut, None, "hashlib_unavailable")
            else:
                h = hashlib.sha256()
                for plane in lut.table:
                    for row in plane:
                        for px in row:
                            h.update(struct.pack("<3d", *px))
                _LUT_CACHE = (lut, h.hexdigest(), None)
        return _LUT_CACHE


DEFAULT_WAVES = ((1.0, 0.3, 60.0, 0.35, 0.6, 8.0),
                 (0.6, -1.0, 23.0, 0.18, 0.5, 5.5),
                 (-0.8, 0.5, 9.0, 0.07, 0.4, 3.8))


def _is_num(v):
    return isinstance(v, (int, float)) and not isinstance(v, bool) \
        and math.isfinite(v)


def _validate_config(cfg):
    # REV-05: every rejection is a named INVALID_CONFIG; missing
    # keys, bools-as-numbers, NaN/inf, empty waves all rejected
    # before anything is owned.
    if not isinstance(cfg, dict):
        raise M8AdapterError("INVALID_CONFIG", "config must be a dict")
    for key in ("lat_deg", "lon_deg"):
        if key not in cfg:
            raise M8AdapterError("INVALID_CONFIG", f"missing {key}")
    lat, lon = cfg["lat_deg"], cfg["lon_deg"]
    if not _is_num(lat) or not _is_num(lon) \
            or not (-90.0 <= lat <= 90.0) or not (-180.0 <= lon <= 180.0):
        raise M8AdapterError("INVALID_CONFIG", "lat/lon invalid")
    for key in ("enabled", "use_lut", "gameplay_query_enabled",
                "lut_clamp"):
        if key in cfg and not isinstance(cfg[key], bool):
            raise M8AdapterError("INVALID_CONFIG", f"{key} must be bool")
    exp = cfg.get("lut_expected_table_f64_sha256")
    if exp is not None and not (isinstance(exp, str)
                                and len(exp) == 64):
        raise M8AdapterError(
            "INVALID_CONFIG",
            "lut_expected_table_f64_sha256 must be 64-char hex")
    max_waves = cfg.get("max_waves", 8)
    if not isinstance(max_waves, int) or isinstance(max_waves, bool) \
            or max_waves < 1:
        raise M8AdapterError("INVALID_CONFIG", "max_waves must be int>=1")
    waves = cfg["waves"]
    if not isinstance(waves, (list, tuple)) or len(waves) == 0:
        raise M8AdapterError("INVALID_CONFIG", "waves must be non-empty")
    if len(waves) > max_waves:
        raise M8AdapterError("INVALID_CONFIG", "wave count over cap")
    for w in waves:
        if not isinstance(w, (list, tuple)) or len(w) != 6 \
                or not all(_is_num(v) for v in w):
            raise M8AdapterError("INVALID_CONFIG", "wave param not finite")
        if w[2] <= 0 or w[3] < 0 or not (0.0 <= w[4] <= 1.0):
            raise M8AdapterError("INVALID_CONFIG", "wave param out of range")
    turb = cfg.get("turbidity", 1.0)
    if not _is_num(turb) or turb <= 0:
        raise M8AdapterError("INVALID_CONFIG", "turbidity must be > 0")


class M8Adapter:
    """Contract-surface harness. Lifecycle (C1.1):
    Create -> configure -> start (= state 'initialized',
    kept for compatibility) <-> pause/resume -> stop/abort
    -> shutdown (release). init(config) = configure+start.
    Illegal transitions raise named LIFECYCLE errors, never
    silent no-ops (second shutdown included). Feature flag
    default OFF: flag-off allocates nothing and update/render
    return the named fallback. Output is scene-linear
    Rec.709/D65 radiance, linear_identity transfer, NO
    exposure/tonemap (single point in M9/LIGHT FX).
    All public entry points serialize on the adapter RLock.
    """

    def __init__(self, resource_factory=None):
        self._factory = resource_factory
        self.state = "uninitialized"
        self.enabled = False
        self._cfg = None
        self._ledger = None
        self._sky_state = None
        self._jobs = []          # AsyncJob registry (bounded)
        self.generation = 0      # increments per successful start
        self._token = None       # current generation token
        self._lut = None         # bound frozen LUT or None
        self._lut_identity = None
        self.failure_code = None
        self.last_teardown_report = None
        self.device_lost_count = 0
        self.last_device_lost_report = None
        self.last_recovery_report = None
        self._lock = threading.RLock()

    # -- internal helpers (adapter lock held by caller) --
    def _reset_failed_locked(self):
        # REV-03: every init/configure/start failure lands in
        # ONE state: uninitialized, enabled False, no residue.
        if self._token is not None:
            self._token.invalidate()
        self.state = "uninitialized"
        self.enabled = False
        self._cfg = None
        self._ledger = None
        self._sky_state = None
        self._jobs = []
        self._token = None
        self._lut = None
        self._lut_identity = None
        self.failure_code = None
        self.last_device_lost_report = None
        self.last_recovery_report = None

    def _bind_lut_locked(self, cfg):
        """use_lut: build/verify frozen LUT-BR-1.0.0 identity.
        Mismatch (incl. injected expected hash) is a named,
        observable fallback status on the reference path --
        never a silent substitute table (C4.5)."""
        if not cfg.get("use_lut", False):
            self._lut, self._lut_identity = None, None
            return
        lut, table_sha, build_error = _build_frozen_lut()
        expected = cfg.get("lut_expected_table_f64_sha256") \
            or LUT_TABLE_F64_SHA256
        verified = lut is not None and table_sha == expected \
            and lut.memory_bytes == LUT_MEMORY_BYTES
        self._lut_identity = {
            "lut_id": LUT_ID,
            "table_f64_sha256": table_sha,
            "expected_table_f64_sha256": expected,
            "memory_bytes": (lut.memory_bytes if lut is not None
                             else None),
            "build_error": build_error,
            "domain": {k: list(v) for k, v in LUT_DOMAIN.items()},
            "clamp_enabled": bool(cfg.get("lut_clamp", False)),
            "identity_verified": verified,
            "status": "bound" if verified else
                      "LUT_IDENTITY_MISMATCH_FALLBACK_REFERENCE",
            "fallback": None if verified else
                        "existing_sky_water_path",
        }
        self._lut = lut if verified else None

    def _allocate_locked(self, cfg):
        ledger = ResourceLedger(self._factory)
        try:
            ledger.create("sky_uniform_buffer", "buffer")
            ledger.create("ocean_uniform_buffer", "buffer")
            if cfg.get("use_lut", False):
                ledger.create("sky_lut", "texture")
        except Exception as exc:
            ledger.rollback_all()
            raise M8AdapterError("RESOURCE_CREATE_FAILED",
                                 str(exc)) from exc
        return ledger

    def _prune_jobs_locked(self):
        """C2.2 registry convergence within a generation:
        keep every non-terminal job plus the most recent
        REGISTRY_KEEP_TERMINAL terminal jobs (readable)."""
        terminal = [j for j in self._jobs
                    if j.state in TERMINAL_JOB_STATES]
        if len(terminal) <= REGISTRY_KEEP_TERMINAL:
            return
        drop = set(map(id, terminal[:-REGISTRY_KEEP_TERMINAL]))
        self._jobs = [j for j in self._jobs if id(j) not in drop]

    def _on_job_terminal(self, job):
        # Called with NO job lock held (see AsyncJob).
        with self._lock:
            self._prune_jobs_locked()

    def _teardown_locked(self, reason, fail_code=None):
        """C1.5 explicit steps: cancel in-flight -> await/
        resolve completion (synchronous resolve: cancel is
        an atomic terminal transition, resolve verifies and
        records each job's single terminal state) -> release
        resources in reverse order. Returns the step record."""
        jobs = list(self._jobs)
        resolutions = []
        for job in jobs:            # step 1: cancel / fail
            was = job.state
            if was in ("pending", "running"):
                try:
                    if fail_code is not None:
                        job.fail(fail_code)
                    else:
                        job.cancel()
                except M8AdapterError:
                    pass  # complete/cancel won: single terminal
        for job in jobs:                     # step 2: resolve
            state = job.wait_terminal(timeout=0)
            resolutions.append(
                {"name": job.name, "state": state,
                 "failure_code": job.failure_code,
                 "resolution": ("failed_" + fail_code
                                if fail_code and state == "failed"
                                and job.failure_code == fail_code
                                else "cancelled_by_" + reason
                                if state == "cancelled" else
                                "already_terminal_" + state)})
        released = []
        if self._ledger is not None:         # step 3: release
            before = list(self._ledger.release_order)
            self._ledger.rollback_all()
            released = self._ledger.release_order[len(before):]
        if self._token is not None:
            self._token.invalidate()
        self._jobs = []
        self._sky_state = None
        self.enabled = False
        report = {"reason": reason,
                  "steps": ["cancel", "await_resolve", "release"],
                  "jobs": resolutions,
                  "resources_released": released,
                  "generation": self.generation}
        self.last_teardown_report = report
        return report

    def _enter_failure_locked(self, code):
        """C2.4 unified failure state for invalid update/
        render input: cancel+resolve+release, generation
        invalidated, state 'failure'. Recovery is the
        explicit shutdown() -> init() path."""
        try:
            self._teardown_locked("failure")
        except M8AdapterError:
            pass  # release errors already named in ledger
        self.state = "failure"
        self.failure_code = code

    # -- lifecycle (C1.1) --
    def configure(self, config):
        with self._lock:
            if self.state not in ("uninitialized", "shutdown",
                                  "stopped", "aborted"):
                raise M8AdapterError(
                    "LIFECYCLE", f"configure from {self.state}")
            try:
                if not isinstance(config, dict):
                    raise M8AdapterError("INVALID_CONFIG",
                                         "config dict req")
                cfg = dict(config)
                cfg.setdefault("waves", DEFAULT_WAVES)
                cfg.setdefault("turbidity", 1.0)
                cfg.setdefault("enabled", False)
                _validate_config(cfg)   # reject before owning
            except M8AdapterError:
                self._reset_failed_locked()
                raise
            self._cfg = cfg
            self.state = "configured"
            return self

    def start(self):
        with self._lock:
            if self.state != "configured":
                raise M8AdapterError("LIFECYCLE",
                                     f"start from {self.state}")
            cfg = self._cfg
            try:
                # REV-01: flag OFF allocates NOTHING.
                ledger = self._allocate_locked(cfg) \
                    if cfg["enabled"] \
                    else ResourceLedger(self._factory)
                if cfg["enabled"]:
                    self._bind_lut_locked(cfg)
                else:
                    self._lut, self._lut_identity = None, None
            except M8AdapterError:
                self._reset_failed_locked()
                raise
            self._ledger = ledger
            self.enabled = bool(cfg["enabled"])
            self._sky_state = None
            self._jobs = []
            self.failure_code = None
            self.generation += 1
            self._token = _GenerationToken(self.generation)
            self.state = "initialized"   # started (compat name)
            return self

    def init(self, config):
        """Compatibility: configure + start, atomically."""
        with self._lock:
            self.configure(config)
            return self.start()

    def pause(self):
        with self._lock:
            if self.state != "initialized":
                raise M8AdapterError("LIFECYCLE",
                                     f"pause from {self.state}")
            self.state = "paused"
            return self

    def resume(self):
        with self._lock:
            if self.state != "paused":
                raise M8AdapterError("LIFECYCLE",
                                     f"resume from {self.state}")
            self.state = "initialized"
            return self

    def stop(self):
        """Orderly stop: cancel -> resolve -> release;
        configure/init may follow."""
        with self._lock:
            if self.state not in ("initialized", "paused",
                                  "configured", "device_lost"):
                raise M8AdapterError("LIFECYCLE",
                                     f"stop from {self.state}")
            report = self._teardown_locked("stop")
            self.state = "stopped"
            return report

    def abort(self):
        """Immediate abort: same explicit teardown steps,
        distinct terminal lifecycle state."""
        with self._lock:
            if self.state not in ("initialized", "paused",
                                  "configured", "failure",
                                  "device_lost"):
                raise M8AdapterError("LIFECYCLE",
                                     f"abort from {self.state}")
            report = self._teardown_locked("abort")
            self.state = "aborted"
            return report

    def shutdown(self):
        """Release. Second shutdown is a named LIFECYCLE
        error (C1.1 no silent no-op; BATCH-05整改, was
        idempotent). Returns the teardown step record."""
        with self._lock:
            if self.state == "shutdown":
                raise M8AdapterError(
                    "LIFECYCLE", "shutdown from shutdown "
                    "(already released; no silent no-op)")
            report = self._teardown_locked("shutdown")
            self.state = "shutdown"
            return report

    # -- C5 software device-loss simulation (BACKEND-06) --
    def inject_device_lost(self, reason="simulated"):
        """Inject a device-lost event (SOFTWARE SIMULATION;
        real GPU/driver loss NOT COVERED). In-flight jobs get
        exactly one terminal state: pending/running fail named
        DEVICE_LOST unless complete/cancel already won the
        race. Old-generation resources are released and the
        generation token invalidated (stale reads raise
        STALE_GENERATION). State becomes 'device_lost';
        update/render/schedule then raise named DEVICE_LOST
        until recover_device(). Repeated injection while
        already device_lost is idempotent (no double release,
        no second failure cascade). Serialised on the adapter
        lock, so concurrent complete/cancel/shutdown callbacks
        interleave only at whole-operation granularity."""
        with self._lock:
            if self.state == "device_lost":
                report = dict(self.last_device_lost_report or {})
                report["idempotent_repeat"] = True
                return report
            if self.state not in ("initialized", "paused"):
                raise M8AdapterError(
                    "LIFECYCLE",
                    f"device_lost from {self.state}")
            lost_generation = self.generation
            report = self._teardown_locked(
                "device_lost", fail_code="DEVICE_LOST")
            self.state = "device_lost"
            self.failure_code = "DEVICE_LOST"
            self.device_lost_count += 1
            report = dict(report)
            report["steps"] = ["fail_inflight_DEVICE_LOST",
                               "await_resolve", "release",
                               "invalidate_generation"]
            report.update({
                "event": "device_lost", "simulated": True,
                "real_hardware": "NOT_COVERED",
                "reason": reason,
                "lost_generation": lost_generation,
                "idempotent_repeat": False,
                "live_resources_after": self.live_resources})
            self.last_device_lost_report = report
            return report

    # Readable alias for callback-style callers.
    def on_device_lost(self, reason="simulated"):
        return self.inject_device_lost(reason)

    def recover_device(self):
        """Recover from device_lost: rebuild resources for a
        NEW generation (old generation stays invalidated),
        re-bind the frozen LUT when configured, return to
        'initialized' (sky state cleared: update before
        render). Allocation failure is named
        RESOURCE_CREATE_FAILED, leaves state device_lost with
        zero residue, and recovery may be retried."""
        with self._lock:
            if self.state != "device_lost":
                raise M8AdapterError(
                    "LIFECYCLE",
                    f"recover_device from {self.state}")
            cfg = self._cfg
            try:
                ledger = self._allocate_locked(cfg) \
                    if cfg["enabled"] \
                    else ResourceLedger(self._factory)
                if cfg["enabled"]:
                    self._bind_lut_locked(cfg)
                else:
                    self._lut, self._lut_identity = None, None
            except M8AdapterError as exc:
                self.last_recovery_report = {
                    "recovered": False, "error": exc.code,
                    "state": self.state,
                    "live_resources": self.live_resources}
                raise
            self._ledger = ledger
            self.enabled = bool(cfg["enabled"])
            self._sky_state = None
            self._jobs = []
            self.failure_code = None
            self.generation += 1
            self._token = _GenerationToken(self.generation)
            self.state = "initialized"
            report = {"recovered": True, "simulated": True,
                      "real_hardware": "NOT_COVERED",
                      "generation": self.generation,
                      "live_resources": self.live_resources,
                      "enabled": self.enabled}
            self.last_recovery_report = report
            return report

    def recover(self):
        return self.recover_device()

    def _raise_if_device_lost_locked(self, op):
        if self.state == "device_lost":
            raise M8AdapterError(
                "DEVICE_LOST",
                f"{op} before recover_device() "
                f"(lost generation "
                f"{(self.last_device_lost_report or {}).get('lost_generation')})")

    def await_jobs(self, timeout=None):
        """Await/resolve API (C1.5): wait for every registered
        job to reach a terminal state; returns name->state.
        Adapter lock is NOT held while waiting."""
        with self._lock:
            jobs = list(self._jobs)
        return {j.name: j.wait_terminal(timeout=timeout)
                for j in jobs}

    def set_enabled(self, flag):
        """Flag switch (REV-01): off cancels+resolves jobs and
        releases everything, returns to fallback; on allocates
        (and re-binds the frozen LUT) with rollback on failure
        (stays off, named error, zero residue)."""
        with self._lock:
            self._raise_if_device_lost_locked("set_enabled")
            if self.state != "initialized":
                raise M8AdapterError(
                    "LIFECYCLE", f"set_enabled from {self.state}")
            if not isinstance(flag, bool):
                raise M8AdapterError("INVALID_CONFIG",
                                     "flag must be bool")
            if flag == self.enabled:
                return self.enabled
            if not flag:
                self._teardown_locked("flag_off")
                # teardown invalidated the token; a flag-off
                # period is a new readable generation boundary
                self.generation += 1
                self._token = _GenerationToken(self.generation)
                self._ledger = ResourceLedger(self._factory)
                self._cfg["enabled"] = False
                self._lut, self._lut_identity = None, None
                return self.enabled
            ledger = self._allocate_locked(self._cfg)  # may raise
            self._bind_lut_locked(self._cfg)
            self._ledger = ledger
            self.enabled = True
            self._cfg["enabled"] = True
            return self.enabled

    def describe(self):
        """Review introspection: flags/state/resources/LUT
        identity, no mutation beyond registry pruning."""
        with self._lock:
            self._prune_jobs_locked()
            cfg = self._cfg or {}
            lut_identity = self._lut_identity
            if lut_identity is None and cfg.get("use_lut"):
                lut_identity = {
                    "lut_id": LUT_ID,
                    "status": "not_built_flag_off",
                    "identity_verified": False,
                    "clamp_enabled":
                        bool(cfg.get("lut_clamp", False)),
                    "fallback": "existing_sky_water_path"}
            return {"state": self.state, "enabled": self.enabled,
                    "generation": self.generation,
                    "live_resources": self.live_resources,
                    "use_lut": bool(cfg.get("use_lut", False)),
                    "lut_identity": lut_identity,
                    "lut_clamp": bool(cfg.get("lut_clamp", False)),
                    "gameplay_query_enabled":
                        bool(cfg.get("gameplay_query_enabled",
                                     False)),
                    "jobs": [(j.name, j.state, j.generation)
                             for j in self._jobs
                             if j.generation == self.generation],
                    "failure_code": self.failure_code,
                    "device_lost_count": self.device_lost_count,
                    "last_device_lost":
                        self.last_device_lost_report,
                    "last_recovery": self.last_recovery_report,
                    "threading_available":
                        THREADING_AVAILABLE,
                    "exposure_applied": False,
                    "contract": CONTRACT_STATUS}

    def schedule_async(self, name):
        """Register an async job (e.g. future LUT build).
        Generation check + registration are atomic under the
        adapter lock (pre-fix generation pollution 128/200)."""
        with self._lock:
            self._raise_if_device_lost_locked("schedule_async")
            if self.state != "initialized":
                raise M8AdapterError(
                    "LIFECYCLE",
                    f"schedule_async from {self.state}")
            if not self.enabled:
                raise M8AdapterError(
                    "FLAG_DISABLED",
                    "schedule_async while flag off")
            self._prune_jobs_locked()
            job = AsyncJob(name, generation=self.generation,
                           owner=self, token=self._token)
            self._jobs.append(job)
            return job

    def update(self, utc_instant, sim_time_s):
        """Injected clocks only (multi-clock rule); no wall
        clock. Invalid input -> named error + unified
        failure state (C2.4), recover via shutdown->init."""
        with self._lock:
            self._raise_if_device_lost_locked("update")
            if self.state != "initialized":
                raise M8AdapterError("LIFECYCLE",
                                     f"update from {self.state}")
            if not self.enabled:
                return {"fallback": "existing_sky_water_path"}
            if not _is_num(sim_time_s):
                self._enter_failure_locked("INVALID_INPUT")
                raise M8AdapterError("INVALID_INPUT",
                                     "sim_time not finite")
            try:
                elev, az = solar_position(
                    utc_instant, self._cfg["lat_deg"],
                    self._cfg["lon_deg"])
            except Exception as exc:
                self._enter_failure_locked("INVALID_INPUT")
                raise M8AdapterError(
                    "INVALID_INPUT",
                    f"utc_instant invalid: {exc}") from exc
            self._sky_state = {"sun_elev_deg": elev,
                               "sun_az_deg": az,
                               "sim_time_s": float(sim_time_s)}
            return dict(self._sky_state)

    def render_pass_draft(self, camera_pos, view_dir):
        """CPU-reference stand-in for the frame-graph pass.
        NOT a renderer; GPU parity NOT VERIFIED. Descriptor
        declares linear Rec.709/D65, linear_identity transfer,
        units/view/exposure_applied (C3). use_lut renders sky
        through the identity-verified frozen LUT-BR-1.0.0
        with domain enforcement (C4.2): out-of-domain raises
        LUT_INPUT_OUT_OF_DOMAIN unless explicit lut_clamp
        config, which is observable in the output. Invalid
        input (incl. negative camera height, C3.5) raises a
        named error and enters the unified failure state."""
        with self._lock:
            self._raise_if_device_lost_locked("render")
            if self.state != "initialized":
                raise M8AdapterError("LIFECYCLE",
                                     f"render from {self.state}")
            if not self.enabled:      # REV-01 flag check FIRST
                return {"fallback": "existing_sky_water_path"}
            if self._sky_state is None:
                raise M8AdapterError("LIFECYCLE",
                                     "render before update")
            for vec, label in ((camera_pos, "camera_pos"),
                               (view_dir, "view_dir")):
                if not isinstance(vec, (list, tuple)) \
                        or len(vec) != 3 \
                        or not all(_is_num(v) for v in vec):
                    self._enter_failure_locked("INVALID_INPUT")
                    raise M8AdapterError(
                        "INVALID_INPUT",
                        f"{label} must be 3 finite numbers")
            if camera_pos[1] < 0:
                # C3.5: negative values are invalid input,
                # never silently clamped (was max(y, 0)).
                self._enter_failure_locked("INVALID_INPUT")
                raise M8AdapterError(
                    "INVALID_INPUT",
                    "camera height negative: %r" % (camera_pos[1],))
            vlen = math.sqrt(sum(v * v for v in view_dir))
            if vlen == 0:
                self._enter_failure_locked("INVALID_INPUT")
                raise M8AdapterError("INVALID_INPUT",
                                     "view_dir zero")
            vd = tuple(v / vlen for v in view_dir)
            view_elev = math.degrees(
                math.asin(max(-1.0, min(1.0, vd[1]))))
            view_az = math.degrees(math.atan2(vd[0], vd[2]))
            az_diff = abs((view_az
                           - self._sky_state["sun_az_deg"]
                           + 180.0) % 360.0 - 180.0)
            elev = self._sky_state["sun_elev_deg"]
            lut_used, lut_clamped, clamped_axes = False, False, []
            if self._lut is not None:
                sample_in = {"sun_elev_deg": elev,
                              "view_elev_deg": view_elev,
                              "azimuth_diff_deg": az_diff}
                clamped_in = {}
                for axis, (lo, hi) in LUT_DOMAIN.items():
                    v = sample_in[axis]
                    if not (lo <= v <= hi):
                        clamped_axes.append(axis)
                    clamped_in[axis] = min(max(v, lo), hi)
                if clamped_axes and not self._cfg.get(
                        "lut_clamp", False):
                    self._enter_failure_locked(
                        "LUT_INPUT_OUT_OF_DOMAIN")
                    raise M8AdapterError(
                        "LUT_INPUT_OUT_OF_DOMAIN",
                        "sun=%r view=%r az=%r outside domain "
                        "sun[-2,60] view[0,90] az[0,180] "
                        "(axes: %s); explicit lut_clamp "
                        "config required"
                        % (elev, view_elev, az_diff,
                           ",".join(clamped_axes)))
                lut_clamped = bool(clamped_axes)
                # Trilinear sample; view=90 canonical zenith
                # row is azimuth-independent (C4.3).
                sky = self._lut.sample(
                    clamped_in["sun_elev_deg"],
                    clamped_in["view_elev_deg"],
                    clamped_in["azimuth_diff_deg"])
                lut_used = True
            else:
                sky = sky_radiance_approx(
                    elev, view_elev, az_diff,
                    altitude_m=camera_pos[1],
                    turbidity=self._cfg["turbidity"])
            az = math.radians(self._sky_state["sun_az_deg"])
            el = math.radians(max(elev, 0.0))
            sun_dir = (math.cos(el) * math.sin(az), math.sin(el),
                       math.cos(el) * math.cos(az))
            ocean = ocean_shade_reference(
                camera_pos[0], camera_pos[2],
                self._sky_state["sim_time_s"], self._cfg["waves"],
                vd, sun_dir, sky_color=sky)
            trans = atmosphere_transmittance(1000.0)
            lut_status = (self._lut_identity or {}).get("status")
            return {
                "linear_sky_radiance": sky,
                "linear_ocean_color": ocean["color"],
                "ocean_normal": ocean["normal"],
                "transmittance_1km": trans,
                "view_elev_deg": view_elev,
                "azimuth_diff_deg": az_diff,
                "camera_height_m": camera_pos[1],
                # C3 descriptor set
                "color_space": "linear_rec709_d65",
                "primaries": "Rec.709",
                "white_point": "D65",
                "transfer": "linear_identity",
                "units": "scene_linear_radiance_"
                         "arbitrary_sun_approx_1",
                "view": {"view_elev_deg": view_elev,
                         "azimuth_diff_deg": az_diff,
                         "camera_height_m": camera_pos[1]},
                "exposure_applied": False,
                # C4 LUT observability
                "sky_source": "lut_br_1_0_0" if lut_used else
                              "reference_sky_radiance_approx",
                "lut_used": lut_used,
                "lut_identity_status": lut_status,
                "lut_fallback": (self._lut_identity or {})
                                .get("fallback"),
                "lut_clamp_enabled":
                    bool(self._cfg.get("lut_clamp", False)),
                "lut_clamped": lut_clamped,
                "lut_clamped_axes": clamped_axes
                                    if lut_clamped else [],
            }

    def sample_height_normal(self, x, z, sim_time_s):
        """Contract 8.1: pure-function query, default NOT for
        gameplay/physics (flag separate, default off)."""
        with self._lock:
            self._raise_if_device_lost_locked("query")
            if self.state != "initialized":
                raise M8AdapterError("LIFECYCLE",
                                     f"query from {self.state}")
            if not self._cfg.get("gameplay_query_enabled", False):
                raise M8AdapterError(
                    "QUERY_DISABLED",
                    "gameplay height query flag is off")
            if not all(_is_num(v) for v in (x, z, sim_time_s)):
                raise M8AdapterError("INVALID_INPUT",
                                     "query input not finite")
            dx, dy, dz, nx, ny, nz = gerstner_waves(
                x, z, sim_time_s, self._cfg["waves"])
            return {"height_m": dy, "normal": (nx, ny, nz),
                    "displacement_m": (dx, dy, dz)}

    @property
    def live_resources(self):
        with self._lock:
            return 0 if self._ledger is None \
                else self._ledger.live_count
