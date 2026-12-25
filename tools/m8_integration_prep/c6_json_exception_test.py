#!/usr/bin/env python3
"""C6 JSON exception-path tests (BACKEND-08 task 1).

GPT 2026-12-16 05:31 PASS WITH CONDITIONS: C5 OPEN, real
device NOT COVERED, threshold not lowered; C6 CANDIDATE,
apply for VERIFIED only after completing: JSON exception
paths, optional-capability degradation, fallback-declaration
consistency, complete embed call, C1-C5 regression. This
script covers the JSON leg: mini_json illegal input /
non-serializable / circular / over-deep input must raise the
named MiniJsonError (never RecursionError/TypeError, never
fabricated output); valid output must round-trip through the
real stdlib json parser; truncated/malformed probe evidence
must degrade named via probe.parse_evidence_text (never an
uncaught JSONDecodeError, never a partial object). Exit 1 on
any violation.
"""
import argparse
import json
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, HERE)
import mini_json  # noqa: E402
import c6_platform_probe as probe  # noqa: E402

checks, violations = [], []


def check(name, ok, detail=""):
    checks.append({"name": name, "pass": bool(ok),
                   "detail": str(detail)[:300]})
    if not ok:
        violations.append(f"{name}: {detail}")


def expect_named(name, fn):
    try:
        out = fn()
    except mini_json.MiniJsonError as e:
        check(name, True, f"MiniJsonError: {e}")
        return
    except Exception as e:  # noqa: BLE001 - wrong type = fail
        check(name, False,
              f"unnamed {type(e).__name__}: {e}")
        return
    check(name, False, f"no error, fabricated output {out!r}")


def roundtrip(name, obj, **kw):
    try:
        text = mini_json.dumps(obj, **kw)
        back = json.loads(text)
    except Exception as e:  # noqa: BLE001
        check(name, False, f"{type(e).__name__}: {e}")
        return
    # tuples serialize as arrays (JSON has no tuple)
    expect = json.loads(json.dumps(obj))
    check(name, back == expect, f"{text[:120]} -> {back!r}")


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--json-out", default=os.path.join(
        REPO, "docs", "reports", "backend08",
        "c6_json_exception_test.json"))
    args = ap.parse_args(argv)

    # --- non-finite floats, top-level and nested ---
    for label, val in (("nan", float("nan")),
                       ("inf", float("inf")),
                       ("neg_inf", float("-inf"))):
        expect_named(f"nonfinite_{label}",
                     lambda v=val: mini_json.dumps(v))
        expect_named(f"nonfinite_nested_{label}",
                     lambda v=val: mini_json.dumps(
                         {"a": [1, {"b": v}]}))
    # --- unsupported / non-serializable types ---
    for label, val in (("set", {1, 2}), ("bytes", b"xy"),
                       ("bytearray", bytearray(b"x")),
                       ("complex", 1 + 2j),
                       ("object", object()),
                       ("function", len)):
        expect_named(f"unsupported_{label}",
                     lambda v=val: mini_json.dumps({"k": v}))
    # --- non-string dict keys ---
    for label, key in (("int", 1), ("tuple", (1, 2)),
                       ("none", None), ("bool", True),
                       ("float", 1.5)):
        expect_named(f"nonstring_key_{label}",
                     lambda k=key: mini_json.dumps({k: 1}))
    # --- circular references (BACKEND-08 fix) ---
    cyc_list = []
    cyc_list.append(cyc_list)
    expect_named("circular_list",
                 lambda: mini_json.dumps(cyc_list))
    cyc_dict = {}
    cyc_dict["self"] = cyc_dict
    expect_named("circular_dict",
                 lambda: mini_json.dumps(cyc_dict))
    inner = {"x": []}
    inner["x"].append(inner)
    expect_named("circular_mixed",
                 lambda: mini_json.dumps(inner))
    # shared sub-object (DAG, not a cycle) must still work
    shared = [1, 2]
    roundtrip("shared_subobject_dag",
              {"a": shared, "b": shared})
    # --- over-deep nesting named, not RecursionError ---
    deep = cur = []
    for _ in range(mini_json.MAX_DEPTH + 50):
        nxt = []
        cur.append(nxt)
        cur = nxt
    expect_named("overdeep_nesting",
                 lambda: mini_json.dumps(deep))
    # --- illegal indent ---
    for label, ind in (("negative", -1), ("str", "  "),
                       ("bool", True), ("float", 1.5)):
        expect_named(f"illegal_indent_{label}",
                     lambda i=ind: mini_json.dumps(
                         {"a": 1}, indent=i))
    # --- valid round-trips through real json parser ---
    roundtrip("roundtrip_scalars",
              {"i": -7, "f": 0.1, "big": 2 ** 70,
               "t": True, "f2": False, "n": None,
               "neg_zero": -0.0, "exp": 1.25e-9})
    roundtrip("roundtrip_nested",
              {"a": [1, [2, {"b": "c"}]], "empty_list": [],
               "empty_dict": {}, "tuple": (1, "x")})
    roundtrip("roundtrip_escapes",
              {"q": 'a"b\\c\nd\te\rf\bg\fh',
               "ctl": "\x00\x01\x1f"})
    roundtrip("roundtrip_unicode",
              {"zh": "零号站", "emoji": "\U0001F600"})
    roundtrip("roundtrip_lone_surrogate",
              {"s": "a\ud800b"})
    roundtrip("roundtrip_indent_sort",
              {"b": 1, "a": [3, 2]}, indent=2,
              sort_keys=True)
    # sort_keys actually sorts
    check("sort_keys_order",
          mini_json.dumps({"b": 1, "a": 2}, sort_keys=True)
          == '{"a":2,"b":1}')
    check("float_repr_exact",
          json.loads(mini_json.dumps(math.pi)) == math.pi)

    # --- probe evidence parse degradation (named) ---
    good = mini_json.dumps({"a": [1, 2], "b": "x"}, indent=1)
    obj, status = probe.parse_evidence_text(good)
    check("parse_good_evidence",
          obj == {"a": [1, 2], "b": "x"}
          and status == "parsed_stdlib_json", status)
    bad_cases = [
        ("truncated_mid_object", good[:len(good) // 2]),
        ("truncated_mid_string", '{"a": "xy'),
        ("trailing_garbage", good + " garbage"),
        ("empty", ""), ("whitespace_only", "  \n "),
        ("not_json", "hello"), ("single_quotes", "{'a':1}"),
        ("nan_literal", '{"a": NaN}'),  # stdlib accepts NaN;
        # recorded below, must not crash either way
    ]
    for label, text in bad_cases:
        obj, status = probe.parse_evidence_text(text)
        if label == "nan_literal":
            # Python json accepts NaN by default; either a
            # parsed value or named degradation is honest,
            # an exception escaping is not.
            check("parse_nan_literal_no_crash",
                  obj is not None
                  or status.startswith("NOT_COVERED"),
                  status)
            continue
        check(f"parse_degrades_named_{label}",
              obj is None
              and status.startswith("NOT_COVERED"),
              status)
    for label, val in (("int_input", 42), ("none_input", None),
                       ("dict_input", {"a": 1})):
        obj, status = probe.parse_evidence_text(val)
        check(f"parse_degrades_named_{label}",
              obj is None
              and status.startswith("NOT_COVERED"), status)
    # dumps_json non-serializable must raise named-ish
    # (TypeError from stdlib / MiniJsonError), never stringify
    try:
        text, st = probe.dumps_json({"k": {1, 2}})
        check("probe_dumps_nonserializable_named", False,
              f"silently serialized: {text} {st}")
    except (mini_json.MiniJsonError, TypeError,
            ValueError) as e:
        check("probe_dumps_nonserializable_named", True,
              f"{type(e).__name__}: {e}")

    result = {
        "authority": "GPT 2026-12-16 05:31 PASS WITH "
                     "CONDITIONS; BACKEND-08 task 1; C6 "
                     "CANDIDATE (VERIFIED only applied for, "
                     "not self-declared)",
        "scope": "mini_json serializer exception paths + "
                 "probe evidence parse degradation; "
                 "mini_json remains serializer-only, no "
                 "parser claimed",
        "checks": checks,
        "checks_pass": sum(c["pass"] for c in checks),
        "checks_total": len(checks),
        "violations": violations,
        "not_covered": [
            "JSON parsing inside embed without stdlib json "
            "(named NOT_COVERED)",
            "real embed runtime (simulated locally)",
            "C6 VERIFIED (application only, GPT decides)"],
    }
    os.makedirs(os.path.dirname(os.path.abspath(
        args.json_out)), exist_ok=True)
    with open(args.json_out, "w") as f:
        json.dump(result, f, indent=1)
        f.write("\n")
    print(f"checks {result['checks_pass']}/{len(checks)} "
          f"violations={violations}")
    print("evidence ->", args.json_out)
    return 1 if violations else 0


if __name__ == "__main__":
    sys.exit(main())
