#!/usr/bin/env python3
"""WF-M5-009 P2 audit: the physics panel stays read-only.

The panel model and UI may only consume the public snapshot API
and debug frames. Any physics-mutating call in panel sources is
a failure: observation must never write physics state (design
s.3). Usage: check_physics_panel_readonly.py <file> [<file>...]
"""
import re
import sys

FORBIDDEN = (
    r"step_once",
    r"register_body",
    r"unregister_body",
    r"set_body_",
    r"apply_impulse",
    r"apply_angular_impulse",
    r"wake_body",
    r"wake_region",
    r"activate_region",
    r"deactivate_region",
    r"sync_regions",
    r"queue_teleport_commit",
    r"invalidate_contacts",
    r"save_world_and_physics",
    r"save_physics",
    r"set_region_budget",
    r"set_narrowphase_config",
    r"recook_shape",
    r"request_shape",
    r"record_step",
    r"record_anomaly",
    r"record_persistence",
    r"observatory\(\)\s*\.\s*record",
    r"observatory_\s*\.",
)

REQUIRED = (
    (r"observatory_snapshot", "panel must consume the public snapshot API"),
    (r"debug_frame", "panel must consume debug frames"),
)


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: check_physics_panel_readonly.py <file> [<file>...]")
        return 2
    failures = []
    combined = ""
    for path in sys.argv[1:]:
        with open(path, "r", encoding="utf-8") as handle:
            text = handle.read()
        combined += text
        for pattern in FORBIDDEN:
            for match in re.finditer(pattern, text):
                line = text[: match.start()].count("\n") + 1
                failures.append(f"{path}:{line}: forbidden physics-mutating token /{pattern}/")
    for pattern, why in REQUIRED:
        if not re.search(pattern, combined):
            failures.append(f"missing required usage /{pattern}/: {why}")
    if failures:
        for failure in failures:
            print(failure)
        return 1
    print("PHYSICS_PANEL_READONLY_OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
