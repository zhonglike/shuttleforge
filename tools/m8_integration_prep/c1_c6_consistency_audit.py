#!/usr/bin/env python3
"""P4 C1-C6 contract consistency audit (BACKEND-06,
extended BACKEND-07/08/09/10/11).

GPT 2026-12-16 06:10 (closure, window 6b21baba):
PARTIAL, Linux Adapter lifecycle PASS, C6 Linux
VERIFIED deferred pending process-level close path;
WF-C6-LINUX-LIFECYCLE-CLOSURE-001 close evidence
8 scenarios x 3 rounds; finalize/re-init
UNSUPPORTED -- HISTORICAL FAILURE RETAINED;
BACKEND-10/11 independent of M8 merge transaction.

GPT 2026-12-16 06:06 (BACKEND-10): PARTIAL, native C
host subset PASS, finalize/re-init FAIL/OPEN retained;
process-level interpreter + Adapter instance multi-cycle
contract implemented (330 cycles / 3 process runs);
subinterpreter experiment only; Windows embed separate
task NOT COVERED; VERIFIED not self-declared.

GPT 2026-12-16 05:59 (BACKEND-09): C6 software
verification PASS, overall VERIFIED deferred; real
embed runtime loop (native C host + libpython) now
covered on local CPython; Windows real embed and real
GPU NOT COVERED; status string unchanged.

GPT 2026-12-16 04:42 PASS WITH CONDITIONS: C5 thread sub-item
CLOSED / adapter CONFORMANT, C6 Windows ACCEPTED / embed
NOT COVERED, overall CANDIDATE, merge to main waits for B50.
This audit cross-checks, in one place: contract status string
vs ruling, dependency graph acyclicity, adapter implementation
surface per clause family, and frozen LUT-BR-1.0.0 asset hashes
(manifest source files + table identity) unchanged. It does
not re-run the 23-clause behavioural audit or heavy
regressions (memory-tight host; those evidences stand).
Exit 1 on any inconsistency.
"""
import argparse
import hashlib
import json
import os
import sys
from datetime import datetime, timezone

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, HERE)
import adapter as ad  # noqa: E402

violations, checks = [], []


def check(name, ok, detail=""):
    checks.append({"name": name, "pass": bool(ok),
                   "detail": str(detail)[:300]})
    if not ok:
        violations.append(f"{name}: {detail}")


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--json-out", default=os.path.join(
        REPO, "docs", "reports", "backend11",
        "c1_c6_consistency_audit.json"))
    args = ap.parse_args(argv)
    # --- status string vs 04:42 ruling ---
    parts = ad.CONTRACT_STATUS.split(";")
    check("status_components", parts == [
        "C1-C4_FROZEN_1.0.0", "OVERALL_CANDIDATE",
        "C5_THREAD_CLOSED",
        "C5_DEVICE_LOST_SOFTWARE_SIM_REAL_NOT_COVERED",
        "C6_WINDOWS_ACCEPTED_EMBED_NOT_COVERED"], parts)
    for stale in ("OVERALL_DRAFT", "C5_OPEN", "C6_CANDIDATE"):
        check(f"status_no_stale_{stale}",
              stale not in ad.CONTRACT_STATUS)

    # --- dependency graph ---
    ok, cycle = ad.check_dependency_graph()
    check("dependency_graph_acyclic", ok, cycle)
    check("adapter_deps_one_way",
          ad.DEPENDENCY_GRAPH["m8_adapter"]
          == ["sky_prototype", "ocean_prototype",
              "scene_asset_wave_params"]
          and not any("m8_adapter" in v for k, v in
                      ad.DEPENDENCY_GRAPH.items()
                      if k in ("sky_prototype",
                               "ocean_prototype")),
          ad.DEPENDENCY_GRAPH)

    # --- implementation surface per clause family ---
    surface = {
        "C1_lifecycle": ["configure", "start", "pause",
                         "resume", "stop", "abort", "shutdown",
                         "init", "await_jobs", "set_enabled",
                         "describe"],
        "C2_generation_async": ["schedule_async"],
        "C5_device_recovery": ["inject_device_lost",
                               "on_device_lost",
                               "recover_device", "recover"],
        "C3_C4_render": ["update", "render_pass_draft",
                         "sample_height_normal"],
    }
    for family, methods in surface.items():
        missing = [m for m in methods
                   if not callable(getattr(ad.M8Adapter, m, None))]
        check(f"surface_{family}", not missing, missing)

    a = ad.M8Adapter().init(
        {"lat_deg": 38.9, "lon_deg": 121.6, "enabled": True,
         "use_lut": True, "lut_clamp": True})
    a.update(datetime(2026, 6, 21, 4, tzinfo=timezone.utc), 0.0)
    r = a.render_pass_draft((0, 10, 0), (0, 0.5, 1))
    check("C3_descriptor",
          r["color_space"] == "linear_rec709_d65"
          and r["primaries"] == "Rec.709"
          and r["white_point"] == "D65"
          and r["transfer"] == "linear_identity"
          and r["exposure_applied"] is False
          and "units" in r and "view" in r, sorted(r))
    check("C4_lut_bound_identity",
          r["sky_source"] == "lut_br_1_0_0"
          and a.describe()["lut_identity"]["identity_verified"]
          is True, a.describe()["lut_identity"])
    check("C4_dual_gate_policy",
          ad.DUAL_GATE["abs_gate"] == 1e-3
          and ad.DUAL_GATE["rel_gate"] == 0.03
          and ad.DUAL_GATE["rel_ref_floor"] == 0.01)
    check("describe_status_matches",
          a.describe()["contract"] == ad.CONTRACT_STATUS)
    a.shutdown()

    # --- frozen assets unchanged ---
    manifest_path = os.path.join(
        REPO, "docs", "reports", "lut-frozen",
        "lut_br_1_0_0_manifest.json")
    with open(manifest_path) as f:
        manifest = json.load(f)
    check("manifest_table_hash_matches_adapter",
          manifest["hashes_sha256"]["table_f64"]
          == ad.LUT_TABLE_F64_SHA256)
    check("manifest_memory_matches_adapter",
          manifest["configuration"]["memory_model_bytes"]
          == ad.LUT_MEMORY_BYTES)
    frozen = []
    for entry in manifest["source_files"]:
        path = os.path.join(REPO, entry["path"])
        h = hashlib.sha256()
        with open(path, "rb") as f:
            for chunk in iter(lambda: f.read(65536), b""):
                h.update(chunk)
        match = h.hexdigest() == entry["sha256"]
        frozen.append({"path": entry["path"],
                       "sha256_match": match})
        check(f"frozen_source_{os.path.basename(entry['path'])}",
              match, entry["path"])
    lut, table_sha, build_error = ad._build_frozen_lut()
    check("frozen_table_recomputed_hash",
          table_sha == manifest["hashes_sha256"]["table_f64"]
          and build_error is None, (table_sha, build_error))

    # --- BACKEND-07 evidence cross-checks (P0/P1/P2) ---
    b07 = os.path.join(REPO, "docs", "reports", "backend07")
    def load07(name):
        with open(os.path.join(b07, name)) as f:
            return json.load(f)
    adm = load07("c5_real_device_admission.json")
    check("b07_admission_verdict_consistent",
          (adm["verdict"] == "ADMITTED")
          == (adm["admitted_device_count"] > 0)
          and all(d["admission"].startswith("NOT ADMITTED")
                  for d in adm["devices"]
                  if d["software_device"]),
          (adm["verdict"], adm["admitted_device_count"]))
    check("b07_real_device_not_covered_honest",
          adm["verdict"] != "ADMITTED"
          or adm["execution"] != "not requested; admission "
          "+ plan only", adm["execution"])
    emb = load07("c6_embed_sim_test.json")
    check("b07_embed_sim_no_violations",
          emb["violations"] == []
          and "no_json" in emb["scenarios"]
          and "no_json_embed_subset_all" in emb["scenarios"],
          emb["violations"])
    joint = load07("c5_joint_regression.json")
    check("b07_joint_regression_5_of_5",
          joint["legs_pass"] == joint["legs_total"] == 5
          and joint["violations"] == [],
          (joint["legs_pass"], joint["violations"]))

    # --- BACKEND-08 evidence cross-checks (tasks 1-6) ---
    b08 = os.path.join(REPO, "docs", "reports", "backend08")
    def load08(name):
        with open(os.path.join(b08, name)) as f:
            return json.load(f)
    jx = load08("c6_json_exception_test.json")
    check("b08_json_exception_no_violations",
          jx["violations"] == []
          and jx["checks_pass"] == jx["checks_total"] > 0,
          (jx["checks_pass"], jx["violations"]))
    mx = load08("c6_capability_matrix_test.json")
    check("b08_capability_matrix_no_violations",
          mx["violations"] == []
          and mx["scenario_count"] == 25
          and "no_all_six_embed_subset" in mx["scenarios"],
          (mx["scenario_count"], mx["violations"]))
    fb = load08("c6_fallback_consistency_test.json")
    check("b08_fallback_consistency_no_violations",
          fb["violations"] == []
          and fb["checks_pass"] == fb["checks_total"] > 0,
          (fb["checks_pass"], fb["violations"]))
    emb8 = load08("c6_embed_sim_test.json")
    check("b08_embed_sim_no_violations",
          emb8["violations"] == [], emb8["violations"])
    joint8 = load08("c5_joint_regression.json")
    check("b08_joint_regression_5_of_5",
          joint8["legs_pass"] == joint8["legs_total"] == 5
          and joint8["violations"] == [],
          (joint8["legs_pass"], joint8["violations"]))
    adm8 = load08("c5_real_device_admission.json")
    check("b08_admission_not_admitted_honest",
          adm8["verdict"] == "NOT ADMITTED"
          and adm8["admitted_device_count"] == 0
          and all(d["admission"].startswith("NOT ADMITTED")
                  for d in adm8["devices"]
                  if d["software_device"])
          and all(s["status"] == "NOT COVERED"
                  for s in adm8["plan"]),
          (adm8["verdict"], adm8["admitted_device_count"]))
    check("b08_c6_verified_not_self_declared",
          "VERIFIED" not in ad.CONTRACT_STATUS
          and "EMBED_NOT_COVERED" in ad.CONTRACT_STATUS,
          ad.CONTRACT_STATUS)

    # --- BACKEND-09 evidence cross-checks (real embed) ---
    b09 = os.path.join(REPO, "docs", "reports", "backend09")
    def load09(name):
        with open(os.path.join(b09, name)) as f:
            return json.load(f)
    emb9 = load09("c6_real_embed_test.json")
    check("b09_real_embed_no_violations",
          emb9["violations"] == [], emb9["violations"])
    required_scenarios = {
        "a_flag_off_chain", "b_use_lut_device_lost",
        "c_malformed_inputs", "d_exception_propagation",
        "e_init_failures_recovery", "f_block_json",
        "f_block_threading", "f_block_hashlib",
        "f_block_all_three", "g_three_cycles_fresh_state",
        "g_finalize_pure_fixture_cycles",
        "platform_limitation_finalize_reinit_real_entry"}
    check("b09_real_embed_scenarios_complete",
          required_scenarios <= set(emb9["scenario_names"])
          and emb9["scenario_count"]
          == len(emb9["scenario_names"]),
          emb9["scenario_names"])
    env9 = emb9["environment"]
    check("b09_real_embed_environment_recorded",
          bool(env9.get("libpython_version"))
          and bool(env9.get("ldd_libpython"))
          and bool(env9.get("compiler"))
          and bool(env9.get("host_binary"))
          and env9.get("compile_exit_code") == 0,
          {k: env9.get(k) for k in (
              "libpython_version", "ldd_libpython",
              "compiler", "compile_exit_code")})
    check("b09_real_embed_host_exit_codes",
          all(s["host_exit_code"] == 0
              for name, s in emb9["scenarios"].items()
              if not name.startswith(
                  "platform_limitation")),
          {n: s["host_exit_code"]
           for n, s in emb9["scenarios"].items()})
    check("b09_first_run_retained",
          emb9.get("first_run") is not None
          and "violations" in emb9["first_run"],
          emb9.get("first_run"))
    lim9 = emb9["platform_limitation"]
    check("b09_platform_limitation_recorded_honest",
          isinstance(lim9.get("reproduced"), bool)
          and bool(lim9.get("explanation"))
          and (lim9["host_exit_code"] != 0)
          == lim9["reproduced"],
          (lim9.get("reproduced"),
           lim9.get("host_exit_code")))
    check("b09_windows_embed_not_covered_honest",
          any("Windows real embed" in item
              for item in emb9["not_covered"]),
          emb9["not_covered"])
    jx9 = load09("c6_json_exception_test.json")
    fb9 = load09("c6_fallback_consistency_test.json")
    check("b09_lightweight_regressions_no_violations",
          jx9["violations"] == []
          and jx9["checks_pass"] == jx9["checks_total"] > 0
          and fb9["violations"] == []
          and fb9["checks_pass"] == fb9["checks_total"] > 0,
          (jx9["checks_pass"], fb9["checks_pass"]))
    check("b09_verified_not_self_declared_status_unchanged",
          "VERIFIED" not in ad.CONTRACT_STATUS
          and "EMBED_NOT_COVERED" in ad.CONTRACT_STATUS
          and "OVERALL_CANDIDATE" in ad.CONTRACT_STATUS,
          ad.CONTRACT_STATUS)

    # --- BACKEND-10 lifecycle cross-checks ---
    b10 = os.path.join(REPO, "docs", "reports", "backend10")
    def load10(name):
        with open(os.path.join(b10, name)) as f:
            return json.load(f)
    lc10 = load10("c6_lifecycle_test.json")
    check("b10_lifecycle_no_violations",
          lc10["violations"] == [], lc10["violations"])
    check("b10_process_runs_3x110_init_finalize_once",
          len(lc10["process_runs"]) == 3
          and all(r["cycles"] >= 100
                  and r["exit_code"] == 0
                  and r["interpreter_init_count"] == 1
                  and r["interpreter_finalize_count"] == 1
                  and r["finalize_status"] == 0
                  for r in lc10["process_runs"])
          and lc10["total_instance_cycles"] >= 300,
          lc10["process_runs"])
    check("b10_failure_injection_non_pollution_evidence",
          all(r["failure_a_cycles"] > 0
              and r["failure_b_cycles"] > 0
              and r["host_exceptions_captured"] > 0
              for r in lc10["process_runs"]),
          lc10["process_runs"])
    check("b10_first_run_retained",
          lc10.get("first_run") is not None
          and len(lc10["first_run"]["violations"]) > 0,
          None if not lc10.get("first_run") else
          len(lc10["first_run"]["violations"]))
    check("b10_subinterpreter_experiment_not_default",
          lc10["subinterpreter_experiment"]["status"]
          == "EXPERIMENT_ONLY_NOT_DEFAULT"
          and lc10["subinterpreter_experiment"]
          ["exit_code"] == 0,
          lc10["subinterpreter_experiment"])
    emb10 = load10("c6_real_embed_test.json")
    check("b10_real_embed_regression_12_scenarios",
          emb10["violations"] == []
          and emb10["scenario_count"] == 12
          and emb10["platform_limitation"]["reproduced"]
          is True
          and emb10["platform_limitation"]
          ["host_exit_code"] != 0,
          (emb10["scenario_count"],
           emb10["platform_limitation"]["host_exit_code"]))
    jx10 = load10("c6_json_exception_test.json")
    fb10 = load10("c6_fallback_consistency_test.json")
    check("b10_lightweight_regressions_no_violations",
          jx10["violations"] == []
          and jx10["checks_pass"] == jx10["checks_total"] > 0
          and fb10["violations"] == []
          and fb10["checks_pass"] == fb10["checks_total"] > 0,
          (jx10["checks_pass"], fb10["checks_pass"]))
    check("b10_verified_not_self_declared_status_unchanged",
          "VERIFIED" not in ad.CONTRACT_STATUS
          and "EMBED_NOT_COVERED" in ad.CONTRACT_STATUS
          and "OVERALL_CANDIDATE" in ad.CONTRACT_STATUS,
          ad.CONTRACT_STATUS)

    # --- closure (BACKEND-11) cross-checks ---
    b11 = os.path.join(REPO, "docs", "reports", "backend11")
    def load11(name):
        with open(os.path.join(b11, name)) as f:
            return json.load(f)
    cl = load11("c6_linux_closure_test.json")
    check("b11_closure_no_violations",
          cl["violations"] == [], cl["violations"])
    check("b11_closure_3rounds_8scenarios_24processes",
          cl["round_count"] == 3
          and cl["scenarios_per_round"] == 8
          and cl["total_processes"] == 24
          and all(len(r["scenarios"]) == 8
                  and all(s["exit_code"] == 0
                          and s["finalize_status"] == 0
                          for s in r["scenarios"])
                  for r in cl["rounds"]),
          cl["total_processes"])
    scen = {s["scenario"]: s
            for r in cl["rounds"] for s in r["scenarios"]}
    check("b11_multi_adapter_release_order",
          scen["S4_multi_adapter"]["release_order"]
          == ["b", "a", "c"],
          scen["S4_multi_adapter"])
    check("b11_atexit_failure_not_propagated_recorded",
          scen["S5_atexit_failure"]
          ["atexit_failure_propagated_to_finalize"]
          is False
          and "deliberate atexit failure"
          in scen["S5_atexit_failure"]["stderr_tail"],
          scen["S5_atexit_failure"]["stderr_tail"][-200:])
    check("b11_thread_close_semantics",
          scen["S6a_nondaemon_thread_close"]["wall_s"]
          >= 1.2
          and scen["S6b_daemon_thread_close"]["wall_s"]
          < 15,
          (scen["S6a_nondaemon_thread_close"]["wall_s"],
           scen["S6b_daemon_thread_close"]["wall_s"]))
    check("b11_unsupported_finalize_mode_named",
          "UNSUPPORTED" in cl["contract"]
          ["finalize_reinit_multi_cycle"]
          and "HISTORICAL FAILURE RETAINED"
          in cl["contract"]
          ["finalize_reinit_multi_cycle"],
          cl["contract"]["finalize_reinit_multi_cycle"])
    lc11 = load11("c6_lifecycle_test.json")
    emb11 = load11("c6_real_embed_test.json")
    jx11 = load11("c6_json_exception_test.json")
    fb11 = load11("c6_fallback_consistency_test.json")
    check("b11_regressions_no_violations",
          lc11["violations"] == []
          and lc11["total_instance_cycles"] >= 300
          and emb11["violations"] == []
          and emb11["scenario_count"] == 12
          and emb11["platform_limitation"]["reproduced"]
          is True
          and jx11["checks_pass"]
          == jx11["checks_total"] > 0
          and fb11["checks_pass"]
          == fb11["checks_total"] > 0,
          (lc11["total_instance_cycles"],
           emb11["scenario_count"]))
    check("b11_verified_not_self_declared_status_unchanged",
          "VERIFIED" not in ad.CONTRACT_STATUS
          and "OVERALL_CANDIDATE" in ad.CONTRACT_STATUS,
          ad.CONTRACT_STATUS)


    table = [
        {"clause": "C1 lifecycle & ownership",
         "status": "FROZEN 1.0.0",
         "depends_on": [],
         "implementation": "adapter lifecycle surface + "
                           "ResourceLedger unique ownership",
         "evidence": "adapter_contract_audit 23 PASS "
                     "(BACKEND-05), surface check here",
         "not_covered": ["native RHI lifecycle"]},
        {"clause": "C2 generation & async",
         "status": "FROZEN 1.0.0",
         "depends_on": ["C1"],
         "implementation": "generation token + AsyncJob "
                           "single terminal + bounded registry",
         "evidence": "c5_race_test 0 violations (BACKEND-05)",
         "not_covered": ["native async"]},
        {"clause": "C3 scene-linear output",
         "status": "FROZEN 1.0.0",
         "depends_on": ["C1"],
         "implementation": "render descriptor Rec.709/D65 "
                           "linear_identity, no exposure",
         "evidence": "descriptor check here + audit C3",
         "not_covered": ["GPU output equivalence"]},
        {"clause": "C4 LUT domain & tolerance",
         "status": "FROZEN 1.0.0 (LUT-BR-1.0.0)",
         "depends_on": ["C3"],
         "implementation": "identity-verified frozen LUT, "
                           "domain rejection / explicit clamp, "
                           "dual-gate policy",
         "evidence": "frozen hashes verified here; 0/7100 "
                     "in frozen manifest",
         "not_covered": ["GPU LUT sampling equivalence"]},
        {"clause": "C5 threading & device recovery",
         "status": "SOFTWARE-SIM SUB-ITEM CLOSED; overall "
                   "OPEN; real device NOT COVERED",
         "depends_on": ["C1", "C2"],
         "implementation": "adapter lock protocol; "
                           "inject_device_lost/recover_device",
         "evidence": "c5_joint_regression 5/5 legs "
                     "(BACKEND-07 P2) + real-device "
                     "admission NOT ADMITTED (P0)",
         "not_covered": ["real GPU/driver device loss",
                         "native callbacks/races",
                         "embed race semantics without "
                         "threading"]},
        {"clause": "C6 platform & fallback",
         "status": "CANDIDATE; BACKEND-09 real embed "
                   "runtime covered on local CPython "
                   "embed (native C host + libpython3.12, "
                   "JSON in/out, exception propagation, "
                   "dependency-missing degradation, "
                   "same-process multi-cycle fresh "
                   "state; BACKEND-10 process-level "
                   "interpreter + Adapter instance "
                   "330 cycles/3 runs; closure "
                   "BACKEND-11 process-level close "
                   "path 8 scenarios x 3 rounds); "
                   "C6 Linux Native C Host VERIFIED "
                   "applied-for only (GPT decides, "
                   "deferred 2026-12-16 06:10); Windows "
                   "real embed NOT COVERED",
         "depends_on": ["C5"],
         "implementation": "c6_platform_probe decide() "
                           "named fallbacks; embed "
                           "optional imports; "
                           "c6_embed_entry.handle JSON "
                           "boundary + c6_embed_host.c "
                           "native host (process default "
                           "contract; finalize and "
                           "subinterpreter modes retained "
                           "as evidence/experiment)",
         "evidence": "Windows probe (BACKEND-05 VM runs) + "
                     "BACKEND-08: json exception paths, "
                     "25-scenario capability matrix, "
                     "fallback declaration consistency, "
                     "C1-C5 joint regression 5/5 + "
                     "BACKEND-09 c6_real_embed_test "
                     "12 scenarios 0 violations + "
                     "BACKEND-10 c6_lifecycle_test "
                     "330 instance cycles 3 process "
                     "runs 0 violations "
                     "(docs/reports/backend10/) + "
                     "closure close-path 24 processes "
                     "0 violations "
                     "(docs/reports/backend11/)",
         "not_covered": ["Windows real embed runtime",
                         "finalize-mode multi-cycle "
                         "re-init UNSUPPORTED -- "
                         "HISTORICAL FAILURE RETAINED "
                         "(CPython 3.12.3 crash; "
                         "process contract avoids it, "
                         "subinterpreter experiment "
                         "only)",
                         "real GPU platform behaviour"]},
    ]
    result = {
        "authority": "GPT 2026-12-16 06:10; "
                     "WF-C6-LINUX-LIFECYCLE-CLOSURE-001 "
                     "process-level close path; "
                     "finalize/re-init UNSUPPORTED -- "
                     "HISTORICAL FAILURE RETAINED; "
                     "C6 Linux VERIFIED applied-for "
                     "only, not self-declared; Windows "
                     "embed NOT COVERED; C5 OPEN real "
                     "device NOT COVERED; contract "
                     "OVERALL CANDIDATE, status string "
                     "unchanged, not frozen; BACKEND-"
                     "10/11 independent of M8 merge "
                     "transaction",
        "contract_status": ad.CONTRACT_STATUS,
        "checks": checks,
        "checks_pass": sum(c["pass"] for c in checks),
        "checks_total": len(checks),
        "c1_c6_table": table,
        "frozen_sources": frozen,
        "violations": violations,
        "open_items": [
            "C5 real hardware device loss/recovery "
            "NOT COVERED (admission NOT ADMITTED on this "
            "host: software devices only; plan S1-S10 in "
            "c5_real_device_admission.json)",
            "C6 Windows real embed runtime NOT COVERED "
            "(WF-C6-WINDOWS-REAL-EMBED-001 independent "
            "task; BACKEND-09/10 cover local CPython "
            "embed via native C host + libpython3.12 "
            "only; VM not connected, queue exclusive)",
            "C6 finalize-mode multi-cycle re-init "
            "UNSUPPORTED -- HISTORICAL FAILURE "
            "RETAINED (CPython 3.12.3 crash, "
            "backend09/10/11 evidence); process-level "
            "contract avoids per-instance finalize; "
            "subinterpreter experiment only",
            "C6 Linux Native C Host VERIFIED: "
            "applied-for only, deferred by GPT "
            "2026-12-16 06:10 pending close path "
            "(now submitted); NOT self-declared",
            "overall CANDIDATE; BACKEND-10/11 "
            "independent increment, main integration "
            "after M8 merge transaction + separate "
            "audit (GPT 06:10)",
            "GPU equivalence / VERIFIED not claimed"],
    }
    out = args.json_out
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "w") as f:
        json.dump(result, f, indent=1, default=str)
    print(f"checks {result['checks_pass']}/{len(checks)} "
          f"violations={violations}")
    print("evidence ->", out)
    return 1 if violations else 0


if __name__ == "__main__":
    sys.exit(main())
