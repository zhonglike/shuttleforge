#!/usr/bin/env python3
"""Validate WEFTFORGE project state file structure.

Ensures the machine-readable recovery state stays well-formed so a fresh
session can resume work without relying on conversation context.

Usage: state_check.py <project_state.json>
"""

import json
import sys

VALID_STATUSES = {
    "PLANNED",
    "RESEARCHING",
    "IMPLEMENTING",
    "IMPLEMENTED",
    "TESTING",
    "VERIFIED",
    "BLOCKED",
    "DEFERRED",
}

REQUIRED_TOP_LEVEL = ["project", "project_id", "milestone", "tasks", "next_actions", "recovery"]


def check(path):
    with open(path, "r", encoding="utf-8") as handle:
        state = json.load(handle)
    problems = []
    for key in REQUIRED_TOP_LEVEL:
        if key not in state:
            problems.append(f"missing top-level key: {key}")
    seen_ids = set()
    for task in state.get("tasks", []):
        task_id = task.get("id", "<missing>")
        if task_id in seen_ids:
            problems.append(f"duplicate task id: {task_id}")
        seen_ids.add(task_id)
        status = task.get("status", "")
        if status not in VALID_STATUSES:
            problems.append(f"task {task_id} has invalid status: {status!r}")
        if status == "VERIFIED" and not task.get("evidence"):
            problems.append(f"task {task_id} is VERIFIED without evidence")
    return problems


def main(argv):
    if len(argv) != 2:
        print(__doc__)
        return 2
    try:
        problems = check(argv[1])
    except (OSError, json.JSONDecodeError) as exc:
        print(f"STATE_CHECK_ERROR {exc}")
        return 2
    if problems:
        for problem in problems:
            print(f"STATE_CHECK_PROBLEM {problem}")
        print(f"STATE_CHECK_FAIL problems={len(problems)}")
        return 1
    print("STATE_CHECK_OK")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
