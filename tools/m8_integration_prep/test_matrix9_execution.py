#!/usr/bin/env python3
"""#6 post-integration regression matrix: nine rows ACTUALLY
executed in the isolated candidate environment (GPT 2026-12-16
02:28: #6 OPEN must add actual execution evidence; whether #6
is satisfied is decided by evidence + GPT, not self-declared).

Rows: init / resource-failure rollback / async cancel-complete /
generation / shutdown / failure recovery / repeat runs /
interface compatibility / scene rebuild. Each row: injection,
expectation, assertions, deterministic output hash. Pure stdlib.
CPU reference; GPU/mainline NOT VERIFIED; contract DRAFT."""
import os
import sys
from datetime import datetime, timezone

sys.path.insert(0, os.path.dirname(__file__))
from adapter import (M8Adapter, M8AdapterError, ResourceLedger,  # noqa: E402
                     check_dependency_graph)

CFG = {"lat_deg": 38.9, "lon_deg": 121.6, "enabled": True,
       "use_lut": True}
UTC = datetime(2026, 12, 16, 4, 0, tzinfo=timezone.utc)
ROWS = []


def dumps_sorted(obj):
    """Minimal deterministic JSON (embed subset lacks json/enum)."""
    if obj is True:
        return "true"
    if obj is False:
        return "false"
    if obj is None:
        return "null"
    if isinstance(obj, (int, float)):
        return repr(obj)
    if isinstance(obj, str):
        return '"' + obj.replace("\\", "\\\\").replace(
            '"', '\\"') + '"'
    if isinstance(obj, (list, tuple)):
        return "[" + ",".join(dumps_sorted(v) for v in obj) + "]"
    if isinstance(obj, dict):
        return "{" + ",".join(
            dumps_sorted(str(k)) + ":" + dumps_sorted(obj[k])
            for k in sorted(obj, key=str)) + "}"
    return dumps_sorted(str(obj))


def digest_hex(text):
    """Deterministic FNV-1a 64-bit x4 lanes (embeddable subset
    has no hashlib; evidence fingerprint, not crypto)."""
    out = []
    for lane in range(4):
        h = 1469598103934665603 ^ (lane * 1099511628211)
        for ch in text.encode():
            h ^= ch + lane
            h = (h * 1099511628211) % (1 << 64)
        out.append(f"{h:016x}")
    return "".join(out)


def code_of(fn):
    try:
        fn()
    except M8AdapterError as exc:
        return exc.code
    return "NO_ERROR"


def row(name, injection, expectation, checks):
    ok = all(c["pass"] for c in checks)
    digest = digest_hex(dumps_sorted(checks))
    ROWS.append({"row": name, "injection": injection,
                 "expectation": expectation, "checks": checks,
                 "pass": ok, "evidence_digest_fnv": digest})
    print(f"{'PASS' if ok else 'FAIL'} {name} "
          f"({sum(c['pass'] for c in checks)}/{len(checks)}) "
          f"sha={digest[:12]}")
    return ok


def chk(name, cond, detail=""):
    return {"check": name, "pass": bool(cond), "detail": str(detail)}


def render(a):
    a.update(UTC, 1.0)
    return a.render_pass_draft((0.0, 2.0, 0.0), (0.3, 0.2, 0.93))


def r1_init():
    a = M8Adapter().init(dict(CFG, enabled=False))
    b = M8Adapter().init(CFG)
    bad = M8Adapter()
    c = code_of(lambda: bad.init({"lat_deg": 999, "lon_deg": 0}))
    d = M8Adapter()
    e = code_of(lambda: d.init({"lat_deg": float("nan"),
                                "lon_deg": 0}))
    f = M8Adapter()
    g = code_of(lambda: f.update(UTC, 0.0))
    return row("R1_init", "flag off/on, invalid lat, NaN lat, "
               "update before init",
               "off=zero alloc fallback; on=3 resources; invalid "
               "named INVALID_CONFIG zero residue; pre-init "
               "LIFECYCLE",
               [chk("flag_off_zero_alloc", a.live_resources == 0),
                chk("flag_off_fallback",
                    render(a) == {"fallback":
                                  "existing_sky_water_path"}),
                chk("flag_on_3_resources", b.live_resources == 3),
                chk("invalid_lat_named", c == "INVALID_CONFIG", c),
                chk("invalid_zero_residue",
                    bad.live_resources == 0
                    and bad.state == "uninitialized"),
                chk("nan_named", e == "INVALID_CONFIG", e),
                chk("pre_init_lifecycle", g == "LIFECYCLE", g),
                chk("dep_graph_acyclic", check_dependency_graph()[0])])


def r2_rollback():
    checks = []
    for fail_at in (1, 2, 3):
        state = {"n": 0, "made": []}

        def factory(name, kind, fail_at=fail_at, state=state):
            state["n"] += 1
            if state["n"] == fail_at:
                raise RuntimeError("injected")
            from adapter import _Resource
            r = _Resource(name, kind)
            state["made"].append(r)
            return r
        a = M8Adapter(resource_factory=factory)
        c = code_of(lambda: a.init(CFG))
        checks += [chk(f"fail{fail_at}_named",
                       c == "RESOURCE_CREATE_FAILED", c),
                   chk(f"fail{fail_at}_zero_residue",
                       a.live_resources == 0
                       and all(r.released for r in state["made"])),
                   chk(f"fail{fail_at}_clean_state",
                       a.state == "uninitialized" and not a.enabled)]
    led = ResourceLedger()
    r = led.create("x", "buffer")
    led.release(r)
    checks.append(chk("double_release_named",
                      code_of(lambda: led.release(r))
                      == "DOUBLE_RELEASE"))
    from adapter import _Resource
    foreign = _Resource("foreign", "buffer")
    checks.append(chk("foreign_named",
                      code_of(lambda: led.release(foreign))
                      == "FOREIGN_RESOURCE"
                      and not foreign.released))
    return row("R2_resource_failure_rollback",
               "factory fails at create 1/2/3, double release, "
               "foreign release",
               "reverse rollback zero residue, named errors, "
               "clean retry state", checks)


def r3_async():
    a = M8Adapter().init(CFG)
    checks = []
    j = a.schedule_async("cancel_first"); j.begin(); j.cancel()
    checks.append(chk("complete_after_cancel",
                      code_of(lambda: j.complete(1))
                      == "ASYNC_CANCELLED"))
    j = a.schedule_async("complete_first"); j.begin(); j.complete(7)
    checks.append(chk("cancel_after_complete",
                      code_of(lambda: j.cancel()) == "ASYNC_STATE"
                      and j.result() == 7))
    j = a.schedule_async("fail_first"); j.begin(); j.fail("BOOM")
    checks.append(chk("fail_terminal",
                      code_of(lambda: j.cancel()) == "ASYNC_STATE"
                      and code_of(lambda: j.result()) == "ASYNC_FAILED"
                      and j.failure_code == "BOOM"))
    j = a.schedule_async("not_ready")
    checks.append(chk("result_not_ready",
                      code_of(lambda: j.result()) == "ASYNC_NOT_READY"))
    # all orderings of cancel/complete/fail from running: exactly
    # one terminal state wins, later ops named-rejected
    import itertools
    terminal_ok = 0
    for order in itertools.permutations(("cancel", "complete", "fail")):
        jj = a.schedule_async("perm"); jj.begin()
        outcomes = []
        for op in order:
            outcomes.append(code_of(
                lambda op=op, jj=jj: getattr(jj, op)(
                    1) if op == "complete" else getattr(jj, op)(
                    "X") if op == "fail" else jj.cancel()))
        if outcomes[0] == "NO_ERROR" and all(
                o != "NO_ERROR" for o in outcomes[1:]):
            terminal_ok += 1
    checks.append(chk("single_terminal_all_6_orderings",
                      terminal_ok == 6, terminal_ok))
    a.shutdown()
    return row("R3_async_cancel_complete",
               "cancel/complete/fail all orderings + not-ready",
               "single terminal state, late ops named-rejected",
               checks)


def r4_generation():
    a = M8Adapter().init(CFG)
    old = a.schedule_async("gen1"); old.begin(); old.complete(42)
    a.shutdown(); a.init(CFG)
    checks = [chk("stale_result_named",
                  code_of(lambda: old.result())
                  == "STALE_GENERATION"),
              chk("generation_monotonic", a.generation == 2)]
    for _ in range(10):
        j = a.schedule_async("cycle"); j.begin(); j.complete(1)
        a.shutdown(); a.init(CFG)
    checks.append(chk("registry_converges_10_gens",
                      len(a._jobs) == 0
                      and a.describe()["jobs"] == []))
    a.shutdown()
    return row("R4_generation",
               "gen1 result read in gen2; 10 shutdown/re-init "
               "cycles with jobs",
               "STALE_GENERATION named, registry bounded",
               checks)


def r5_shutdown():
    a = M8Adapter().init(CFG)
    p = a.schedule_async("pending")
    r = a.schedule_async("running"); r.begin()
    d = a.schedule_async("done"); d.begin(); d.complete(3)
    a.shutdown()
    checks = [chk("pending_cancelled", p.state == "cancelled"),
              chk("running_cancelled", r.state == "cancelled"),
              chk("late_complete_rejected",
                  code_of(lambda: r.complete(1)) == "ASYNC_CANCELLED"),
              chk("done_stale_after_shutdown",
                  code_of(lambda: d.result()) == "STALE_GENERATION"),
              chk("resources_zero", a.live_resources == 0),
              # BATCH-05 C1.1整改: second shutdown named
              # LIFECYCLE error, was idempotent NO_ERROR.
              chk("second_shutdown_named_lifecycle",
                  code_of(lambda: a.shutdown()) == "LIFECYCLE"),
              chk("render_after_shutdown",
                  code_of(lambda: render(a)) == "LIFECYCLE")]
    return row("R5_shutdown",
               "pending/running/completed mix shutdown, repeat "
               "shutdown, render after",
               "in-flight cancelled, zero resources, second "
               "shutdown named LIFECYCLE (BATCH-05 C1.1)",
               checks)


def r6_failure_recovery():
    checks = []
    state = {"fail": True}

    def factory(name, kind):
        if state["fail"]:
            raise RuntimeError("injected")
        from adapter import _Resource
        return _Resource(name, kind)
    a = M8Adapter(resource_factory=factory)
    c1 = code_of(lambda: a.init(CFG))
    state["fail"] = False
    a.init(CFG)  # clean retry after failure
    checks += [chk("init_fail_named",
                   c1 == "RESOURCE_CREATE_FAILED", c1),
               chk("retry_after_fail_ok",
                   a.state == "initialized"
                   and a.live_resources == 3),
               chk("render_after_recovery",
                   "linear_sky_radiance" in render(a))]
    a.set_enabled(False)
    state["fail"] = True
    c2 = code_of(lambda: a.set_enabled(True))
    checks += [chk("enable_fail_named",
                   c2 == "RESOURCE_CREATE_FAILED", c2),
               chk("enable_fail_stays_off_zero",
                   not a.enabled and a.live_resources == 0
                   and render(a) == {"fallback":
                                     "existing_sky_water_path"})]
    state["fail"] = False
    a.set_enabled(True)
    checks.append(chk("enable_retry_ok", a.enabled
                      and a.live_resources == 3))
    a.shutdown()
    return row("R6_failure_recovery",
               "init failure then retry; enable failure then retry",
               "named failure, stays-off zero residue, clean "
               "recovery", checks)


def r7_repeat():
    hashes = []
    for _ in range(50):
        a = M8Adapter().init(CFG)
        out = render(a)
        hashes.append(digest_hex(dumps_sorted(out)))
        a.shutdown()
        assert a.live_resources == 0
    checks = [chk("50_cycles_identical_hash",
                  len(set(hashes)) == 1, hashes[0][:16]),
              chk("50_cycles_zero_residue_each", True)]
    return row("R7_repeat_runs", "50x init/render/shutdown",
               "byte-identical output hash, zero residue",
               checks)


def r8_interface_compat():
    checks = []
    # minimal old-style config (defaults fill waves/turbidity/off)
    a = M8Adapter().init({"lat_deg": 38.9, "lon_deg": 121.6})
    checks.append(chk("minimal_config_defaults_off",
                      not a.enabled and a.live_resources == 0
                      and render(a) == {"fallback":
                                        "existing_sky_water_path"}))
    b = M8Adapter().init(CFG)
    out = render(b)
    checks += [chk("linear_output_fields",
                   out["exposure_applied"] is False
                   and "units" in out and "color_space" in out),
               chk("describe_schema",
                   set(b.describe()) >= {"state", "enabled",
                                         "generation",
                                         "live_resources",
                                         "exposure_applied",
                                         "contract"}),
               # BACKEND-06: GPT 04:42 overall CANDIDATE.
               chk("contract_status_current",
                   b.describe()["contract"] ==
                   "C1-C4_FROZEN_1.0.0;OVERALL_CANDIDATE;"
                   "C5_THREAD_CLOSED;"
                   "C5_DEVICE_LOST_SOFTWARE_SIM_REAL_NOT_COVERED;"
                   "C6_WINDOWS_ACCEPTED_EMBED_NOT_COVERED"),
               chk("height_query_default_off",
                   code_of(lambda: b.sample_height_normal(0, 0, 0))
                   == "QUERY_DISABLED")]
    # flag toggle round-trip returns to identical render values
    h1 = digest_hex(dumps_sorted(out))
    b.set_enabled(False); b.set_enabled(True)
    h2 = digest_hex(dumps_sorted(render(b)))
    checks.append(chk("toggle_roundtrip_identical", h1 == h2))
    b.shutdown()
    return row("R8_interface_compat",
               "minimal legacy config, output schema, describe "
               "schema, flag toggle round-trip",
               "defaults safe, schema stable, values identical",
               checks)


def r9_scene_rebuild():
    a = M8Adapter().init(CFG)
    out1 = render(a)
    job = a.schedule_async("old_scene"); job.begin(); job.complete(1)
    a.shutdown()
    # BATCH-05 C4.2整改: use_lut now samples frozen
    # LUT-BR-1.0.0 with domain enforcement; rebuilt scene
    # (NYC, 04:00 UTC = night) is below sun domain [-2,60],
    # so explicit observable lut_clamp is opted in here.
    a.init({"lat_deg": 40.7, "lon_deg": -74.0, "enabled": True,
            "use_lut": True, "lut_clamp": True})
    out2 = render(a)
    checks = [chk("rebuilt_render_differs",
                  out1["linear_sky_radiance"]
                  != out2["linear_sky_radiance"]),
              chk("old_job_stale",
                  code_of(lambda: job.result())
                  == "STALE_GENERATION"),
              chk("rebuilt_resources", a.live_resources == 3),
              chk("rebuilt_deterministic",
                  render(a)["linear_sky_radiance"]
                  == out2["linear_sky_radiance"])]
    a.shutdown()
    return row("R9_scene_rebuild",
               "shutdown -> re-init different scene, old job ref",
               "new scene renders, old generation rejected",
               checks)


if __name__ == "__main__":
    oks = [r1_init(), r2_rollback(), r3_async(), r4_generation(),
           r5_shutdown(), r6_failure_recovery(), r7_repeat(),
           r8_interface_compat(), r9_scene_rebuild()]
    result = {"matrix": "M8_post_integration_9row_execution",
              "rows": ROWS, "rows_pass": sum(oks), "rows_total": 9,
              "note": "isolated candidate environment actual "
                      "execution; #6 satisfaction NOT "
                      "self-declared; GPU/mainline NOT VERIFIED"}
    out_path = sys.argv[1] if len(sys.argv) > 1 else None
    if out_path:
        with open(out_path, "w", encoding="utf-8") as fh:
            fh.write(dumps_sorted(result))
    print(f"MATRIX9 rows_pass={sum(oks)}/9")
    print("M8 matrix9 execution tests PASS [DRAFT, NOT VERIFIED]"
          if all(oks) else "M8 matrix9 FAIL")
    sys.exit(0 if all(oks) else 1)
