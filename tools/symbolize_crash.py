#!/usr/bin/env python3
"""Symbolize a WEFTFORGE crash report (post-processing, out of process).

The signal handler records raw frame addresses plus the module load base
and end; this tool converts in-module frames to file offsets and resolves
symbols with addr2line. Frames outside [base, end) are reported as
unresolved instead of being fed fabricated offsets (diagnostics review
D-3). A missing end_of_report marker means the report is partial (D-4).

Usage: symbolize_crash.py <crash_report> <binary>
Exit codes: 0 = at least one frame resolved; 1 = nothing resolved or no
frames; 2 = usage / unreadable input.
"""

import re
import subprocess
import sys


def main() -> int:
    if len(sys.argv) != 3:
        print("usage: symbolize_crash.py <crash_report> <binary>", file=sys.stderr)
        return 2
    report_path, binary = sys.argv[1], sys.argv[2]
    try:
        with open(report_path, "r", encoding="utf-8", errors="replace") as handle:
            text = handle.read()
    except OSError as exc:
        print(f"cannot read crash report: {exc}", file=sys.stderr)
        return 2
    base_match = re.search(r"^base=(0x[0-9a-fA-F]+)", text, re.MULTILINE)
    end_match = re.search(r"^end=(0x[0-9a-fA-F]+)", text, re.MULTILINE)
    base = int(base_match.group(1), 16) if base_match else 0
    end = int(end_match.group(1), 16) if end_match else 0
    complete = "end_of_report" in text
    frames = [int(m.group(1), 16) for m in re.finditer(r"^frame (0x[0-9a-fA-F]+)", text, re.MULTILINE)]
    if not frames:
        print("no frames in report", file=sys.stderr)
        print(f"SYMBOLIZED resolved=0 total=0 complete={'yes' if complete else 'no'}")
        return 1

    def in_module(addr: int) -> bool:
        if base == 0:
            return True  # legacy report without a base: best effort
        if end == 0:
            return addr >= base
        return base <= addr < end

    offsets = []
    offset_index = {}
    for i, addr in enumerate(frames):
        if in_module(addr):
            offset_index[i] = len(offsets)
            offsets.append(hex(addr - base) if base else hex(addr))
    lines = []
    if offsets:
        try:
            proc = subprocess.run(
                ["addr2line", "-C", "-f", "-e", binary, *offsets],
                capture_output=True,
                text=True,
                check=False,
            )
            lines = proc.stdout.strip().splitlines()
            if proc.returncode != 0 and not lines:
                print(f"addr2line failed (rc={proc.returncode}): {proc.stderr.strip()}", file=sys.stderr)
        except OSError as exc:
            print(f"addr2line unavailable: {exc}", file=sys.stderr)
    resolved = 0
    for i, frame in enumerate(frames):
        if i not in offset_index:
            print(f"#{i} 0x{frame:x} unresolved (outside module)")
            continue
        j = offset_index[i]
        func = lines[2 * j] if 2 * j < len(lines) else "??"
        loc = lines[2 * j + 1] if 2 * j + 1 < len(lines) else "??:0"
        print(f"#{i} 0x{frame:x} {func} ({loc})")
        if func not in ("??", ""):
            resolved += 1
    print(f"SYMBOLIZED resolved={resolved} total={len(frames)} complete={'yes' if complete else 'no'}")
    return 0 if resolved > 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
