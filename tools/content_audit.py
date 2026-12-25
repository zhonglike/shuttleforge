#!/usr/bin/env python3
"""WEFTFORGE shipping-content audit.

Scans a game build directory for development-only content that must never
ship in a final game: development directives, prompt material, internal
paths, debug markers and tool chatter. Run against game build output, not
against the engine source tree (engine docs legitimately discuss these
terms in a governance context).

Usage:
    content_audit.py <build_dir>   # exit 1 if forbidden content is found
    content_audit.py --self-test   # verify the scanner itself
"""

import os
import sys
import tempfile

FORBIDDEN_MARKERS = [
    "master development directive",
    "system prompt",
    "development keyword",
    "开发关键词",
    "系统提示",
    "内部指令",
    "tool_call",
    "chain-of-thought",
    "<local-path>",
    "weftforge-dev@local",
    "TODO_DEV_ONLY",
    "DEBUG_ONLY_MARKER",
]

TEXT_EXTENSIONS = {".txt", ".json", ".cfg", ".ini", ".xml", ".md", ".csv", ".lua", ".js"}


def scan_directory(root):
    findings = []
    for dirpath, _dirnames, filenames in os.walk(root):
        for name in filenames:
            path = os.path.join(dirpath, name)
            ext = os.path.splitext(name)[1].lower()
            if ext not in TEXT_EXTENSIONS:
                continue
            try:
                with open(path, "r", encoding="utf-8", errors="ignore") as handle:
                    content = handle.read().lower()
            except OSError:
                continue
            for marker in FORBIDDEN_MARKERS:
                if marker.lower() in content:
                    findings.append((path, marker))
    return findings


def self_test():
    with tempfile.TemporaryDirectory() as clean_dir:
        with open(os.path.join(clean_dir, "game.cfg"), "w", encoding="utf-8") as handle:
            handle.write("title = My Game\nvolume = 8\n")
        if scan_directory(clean_dir):
            print("CONTENT_AUDIT_SELFTEST_FAIL clean directory flagged")
            return 1
    with tempfile.TemporaryDirectory() as dirty_dir:
        with open(os.path.join(dirty_dir, "leak.txt"), "w", encoding="utf-8") as handle:
            handle.write("this file mentions a system prompt by accident\n")
        findings = scan_directory(dirty_dir)
        if not findings:
            print("CONTENT_AUDIT_SELFTEST_FAIL dirty directory not flagged")
            return 1
    print("CONTENT_AUDIT_SELFTEST_OK")
    return 0


def main(argv):
    if len(argv) == 2 and argv[1] == "--self-test":
        return self_test()
    if len(argv) != 2:
        print(__doc__)
        return 2
    root = argv[1]
    if not os.path.isdir(root):
        print(f"CONTENT_AUDIT_ERROR not a directory: {root}")
        return 2
    findings = scan_directory(root)
    if findings:
        for path, marker in findings:
            print(f"CONTENT_AUDIT_FINDING {path} marker={marker!r}")
        print(f"CONTENT_AUDIT_FAIL findings={len(findings)}")
        return 1
    print("CONTENT_AUDIT_OK findings=0")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
