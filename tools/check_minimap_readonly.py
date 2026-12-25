#!/usr/bin/env python3
"""WF-EDITOR-001 read-only / teleport-API audit.

The Debug Minimap must never mutate world state directly (hard
failure 10: click bypassing the Teleport API). Phase A/B code
only reads through const references; Phase C click-teleport
issues formal TeleportService requests and never touches
physics directly (contact invalidation rides the WORLD D
adapter path inside the service commit).

This audit greps the minimap sources for forbidden mutation
call sites, and requires the Phase C controller
(minimap_teleport.cpp) to issue/cancel/poll through
TeleportService. The model API is also const-correct
(build_minimap_snapshot takes const WorldPartition&); this
script is the textual belt to that compile-time brace.

Usage: check_minimap_readonly.py <file> [<file> ...]
Exit 0 when clean, 1 with findings otherwise.
"""

import re
import sys

FORBIDDEN = [
    r"\bset_position\s*\(",
    r"\bupsert_load_center\s*\(",
    r"\bremove_load_center\s*\(",
    r"\bset_load_centers\s*\(",
    r"\brequest_load\s*\(",
    r"\bretry_failed\s*\(",
    r"\badopt_chunk\s*\(",
    r"\bcreate_object\s*\(",
    r"\bdestroy_object\s*\(",
    r"\bmark_dirty\s*\(",
    r"\bclear_dirty\s*\(",
    r"\bclear_all_dirty\s*\(",
    r"\bset_state\s*\(",
    r"\brestore_object\s*\(",
    r"\bsave_world\s*\(",
    r"\bsave_chunk\s*\(",
    r"\bload_chunk\s*\(",
    r"\.update\s*\(\s*\)",  # partition/service tick from minimap code
    # Phase C: physics is reached only via the TeleportService
    # adapter path, never directly from editor minimap code.
    r"\bset_body_position\s*\(",
    r"\bset_body_orientation\s*\(",
    r"\binvalidate_contacts\s*\(",
    r"\bregister_body\s*\(",
    r"\bunregister_body\s*\(",
    r"\bPhysicsWorld\b",
    r"\bstep_once\s*\(",
    r"\bsync_regions\s*\(",
    r"\bconst_cast\b",
]

# The Phase C controller must go through the formal
# TeleportService API; if the request path disappears, clicks
# would have to be doing something else.
REQUIRED_IN_CONTROLLER = [
    (r"\bTeleportService\b", "controller must use TeleportService"),
    (r"->request\s*\(", "controller must issue TeleportService requests"),
    (r"->cancel\s*\(", "controller must cancel through TeleportService"),
    (r"->poll\s*\(", "controller status must come from TeleportService::poll"),
]


def main() -> int:
    findings = []
    controller_text = ""
    controller_seen = False
    for path in sys.argv[1:]:
        with open(path, encoding="utf-8") as handle:
            lines = handle.readlines()
        if path.endswith("minimap_teleport.cpp"):
            controller_seen = True
            controller_text = "".join(
                line.split("//", 1)[0] for line in lines
            )
        for number, line in enumerate(lines, start=1):
            code = line.split("//", 1)[0]
            for pattern in FORBIDDEN:
                if re.search(pattern, code):
                    findings.append(
                        f"{path}:{number}: forbidden pattern {pattern}: {line.strip()}"
                    )
    if controller_seen:
        for pattern, why in REQUIRED_IN_CONTROLLER:
            if not re.search(pattern, controller_text):
                findings.append(f"minimap_teleport.cpp: missing {pattern} ({why})")
    if findings:
        print("MINIMAP READ-ONLY AUDIT FAILED")
        for finding in findings:
            print(finding)
        return 1
    print("MINIMAP READ-ONLY AUDIT OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
