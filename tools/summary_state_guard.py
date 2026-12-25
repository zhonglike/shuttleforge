#!/usr/bin/env python3
"""Summary-state anti-regression guard (B177).

Rejects overreaching state upgrades in summary claims: identity
verification alone never implies content/state/continuity/original-
restore/cross-session/cross-boot verification. Each derived claim
requires its own independent evidence flag. Ratios must carry an
explicit state prefix (e.g. RESTORE_NOT_VERIFIED=3/3); bare ratios
(e.g. 3/3) are rejected because they enabled the B173 summary misread.

Input: JSON object on stdin:
  {"identity_verified": bool,
   "claims": {"content_verified": bool, "state_verified": bool,
              "continuity_verified": bool,
              "original_object_restored": bool,
              "cross_session_pass": bool, "cross_boot_pass": bool},
   "evidence": {<same keys>: bool},
   "ratios": ["RESTORE_NOT_VERIFIED=3/3", ...],
   "scope": {"claimed_files": int, "manifest_files": int}}
Optional scope (B178): a claimed audit file count must equal the
manifest file count; a mismatch (e.g. claimed 60 vs manifest 58,
the B176/B177 scope gap) is rejected instead of silently passing.
Exit 0 = accepted, 1 = rejected (named violations), 2 = bad input.
"""
import json
import re
import sys

DERIVED = [
    "content_verified",
    "state_verified",
    "continuity_verified",
    "original_object_restored",
    "cross_session_pass",
    "cross_boot_pass",
]
RATIO_OK = re.compile(r"^[A-Z][A-Z0-9_]*=\d+/\d+$")


def check(doc):
    violations = []
    claims = doc.get("claims", {})
    evidence = doc.get("evidence", {})
    for key in DERIVED:
        if claims.get(key) and not evidence.get(key):
            violations.append(
                f"OVERREACH identity_verified-> {key} without independent evidence"
            )
    for ratio in doc.get("ratios", []):
        if not RATIO_OK.match(str(ratio)):
            violations.append(f"BARE_RATIO {ratio!r} lacks explicit state prefix")
    scope = doc.get("scope")
    if scope is not None:
        claimed = scope.get("claimed_files")
        manifest = scope.get("manifest_files")
        if claimed != manifest:
            violations.append(
                f"SCOPE_COUNT_MISMATCH claimed_files={claimed} "
                f"manifest_files={manifest}"
            )
    return violations


def main():
    try:
        doc = json.load(sys.stdin)
        if not isinstance(doc, dict):
            raise ValueError("top level must be object")
    except Exception as exc:  # noqa: BLE001 - named failure, exit 2
        print(f"GUARD_BAD_INPUT {exc}")
        return 2
    violations = check(doc)
    if violations:
        for v in violations:
            print(f"GUARD_REJECT {v}")
        return 1
    print("GUARD_ACCEPT")
    return 0


if __name__ == "__main__":
    sys.exit(main())
