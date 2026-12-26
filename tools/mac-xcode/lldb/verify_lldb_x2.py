#!/usr/bin/env python3
"""Static verifier for the X2 LLDB debug linkage.

Runs on any OS (the preparation VM is Linux, no Mac/LLDB):
  1. py_compile of weftforge_lldb.py;
  2. every formatter type/field re-grepped against the header
     it claims (a rename in the engine breaks this check);
  3. every preset breakpoint symbol re-grepped against its
     source file, and breakpoints.lldb kept in sync with the
     BREAKPOINTS table;
  4. summary functions exercised against a fake SBValue
     (documented LLDB Python API surface only);
  5. paths referenced by weftforge.lldbinit / README exist;
  6. if an `lldb` binary is on PATH, batch-import the module
     for real; otherwise that step is reported SKIP, never
     silently passed.

This is static evidence only. Loading in Xcode LLDB on a Mac
and hitting EditorApp::frame there stays NOT_VERIFIED (X2
acceptance) until the owner runs it and reports back.
"""

import importlib.util
import py_compile
import re
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
MODULE = HERE / "weftforge_lldb.py"

failures = []
checks = 0


def check(ok, label):
    global checks
    checks += 1
    print("%s %s" % ("ok  " if ok else "FAIL", label))
    if not ok:
        failures.append(label)


def load_module():
    spec = importlib.util.spec_from_file_location(
        "weftforge_lldb", MODULE)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


class FakeValue:
    """Minimal SBValue stand-in: only the API the summaries use."""

    def __init__(self, value=None, children=None, summary=None):
        self._value = value
        self._children = children or {}
        self._summary = summary
        self._array = None

    @classmethod
    def array(cls, items):
        fake = cls()
        fake._array = items
        return fake

    def IsValid(self):
        return True

    def GetChildMemberWithName(self, name):
        return self._children.get(name)

    def GetValue(self):
        return None if self._value is None else str(self._value)

    def GetValueAsUnsigned(self):
        return int(self._value)

    def GetSummary(self):
        return self._summary

    def GetNumChildren(self):
        return len(self._array) if self._array is not None else 0

    def GetChildAtIndex(self, index):
        return FakeValue(self._array[index])


def fields(**kwargs):
    return FakeValue(children={k: FakeValue(v)
                               for k, v in kwargs.items()})


def main():
    # 1. py_compile
    try:
        py_compile.compile(str(MODULE), doraise=True)
        check(True, "py_compile weftforge_lldb.py")
    except py_compile.PyCompileError as exc:
        check(False, "py_compile weftforge_lldb.py: %s" % exc)
        return finish()

    module = load_module()
    check(module.lldb is None or module.lldb is not None,
          "module imports (lldb present=%s)" % (module.lldb is not None))

    # 2. Formatter types/fields vs headers.
    for type_name, func, is_regex, header, needle, field_names in \
            module.FORMATTERS:
        path = REPO / header
        text = path.read_text(encoding="utf-8", errors="replace") \
            if path.is_file() else ""
        check(needle in text,
              "formatter %s: %r in %s" % (type_name, needle, header))
        # Fields must appear inside the struct block itself
        # (needle .. first closing "};"), not just anywhere in
        # the header -- a field rename must break this check.
        block = ""
        if needle in text:
            start = text.index(needle)
            end = text.find("\n};", start)
            block = text[start:end] if end != -1 else text[start:]
        for field_name in field_names:
            check(re.search(r"\b%s\b" % re.escape(field_name),
                            block) is not None,
                  "formatter %s: field %r in struct block of %s"
                  % (type_name, field_name, header))

    # No fake string-view printer: the tree has no such type.
    check(not any("string_view" in t or "StringView" in t
                  for t, *_ in module.FORMATTERS),
          "no std::string_view formatter registered (documented gap)")

    # 3. Breakpoint symbols vs sources + .lldb mirror sync.
    breakpoints_lldb = (HERE / "breakpoints.lldb").read_text(
        encoding="utf-8")
    for group, symbol, source, needle, _inline, _en, _why in \
            module.BREAKPOINTS:
        path = REPO / source
        text = path.read_text(encoding="utf-8", errors="replace") \
            if path.is_file() else ""
        check(needle in text,
              "breakpoint %s (%s): %r in %s"
              % (symbol, group, needle, source))
        check(("breakpoint set --name %s" % symbol)
              in breakpoints_lldb,
              "breakpoints.lldb mirrors %s" % symbol)

    # 4. Summary behaviour on fake SBValues.
    cases = [
        (module.vec3_summary(fields(x=1.5, y=-2, z=0), {}),
         "Vec3(1.5, -2, 0)"),
        (module.vec2_summary(fields(x=0, y=3.25), {}),
         "Vec2(0, 3.25)"),
        (module.quat_summary(fields(x=0, y=0, z=0, w=1), {}),
         "Quat(0, 0, 0, 1)"),
        (module.entity_summary(fields(index=7, generation=3), {}),
         "Entity(index=7, generation=3)"),
        (module.entity_summary(
            fields(index=0xFFFFFFFF, generation=0), {}),
         "Entity(invalid, generation=0)"),
        (module.handle_summary(fields(index=2, generation=9), {}),
         "Handle(index=2, generation=9)"),
        (module.job_handle_summary(fields(id=0), {}),
         "JobHandle(invalid)"),
        (module.job_handle_summary(fields(id=42), {}),
         "JobHandle(id=42)"),
        (module.removed_record_summary(FakeValue(children={
            "entity": fields(index=5, generation=1),
            "component": FakeValue(0xFFFFFFFF),
            "tick": FakeValue(123)}), {}),
         "RemovedRecord(entity=Entity(index=5, generation=1), "
         "component=invalid, tick=123)"),
        (module.shape_handle_summary(FakeValue(children={
            "version": FakeValue(0),
            "content_hash": FakeValue.array([0] * 32)}), {}),
         "ShapeHandle(invalid, version=0)"),
        (module.shape_handle_summary(FakeValue(children={
            "version": FakeValue(2),
            "content_hash": FakeValue.array(
                [0xAB, 0xCD, 0xEF, 0x01] + [0] * 28)}), {}),
         "ShapeHandle(version=2 hash=abcdef01...)"),
        (module.transform_summary(FakeValue(children={
            "position": fields(x=1, y=2, z=3),
            "rotation": fields(x=0, y=0, z=0, w=1),
            "scale": fields(x=1, y=1, z=1)}), {}),
         "Transform(position=Vec3(1, 2, 3), "
         "rotation=Quat(0, 0, 0, 1), scale=Vec3(1, 1, 1))"),
        (module.weak_resource_handle_summary(FakeValue(children={
            "index": FakeValue(4), "generation": FakeValue(1),
            "id": FakeValue(summary='"tex/hero.png"')}), {}),
         'WeakResourceHandle(index=4, generation=1) '
         'id="tex/hero.png"'),
        # Unreadable children degrade, never raise.
        (module.vec3_summary(FakeValue(), {}), "Vec3(?, ?, ?)"),
        (module.entity_summary(FakeValue(), {}),
         "Entity(<unreadable>)"),
    ]
    for got, want in cases:
        check(got == want, "summary %r == %r" % (got, want))

    # 5. Referenced paths exist; init file never flips the
    # load-cwd-lldbinit safety setting on.
    for rel in ("tools/mac-xcode/lldb/weftforge_lldb.py",
                "tools/mac-xcode/lldb/weftforge.lldbinit",
                "tools/mac-xcode/lldb/breakpoints.lldb",
                "tools/mac-xcode/lldb/README.md",
                "tools/mac-xcode/gen_xcode_project.sh",
                "docs/design/MAC_XCODE_METAL_PLAN.md"):
        check((REPO / rel).is_file(), "path exists: %s" % rel)
    init_text = (HERE / "weftforge.lldbinit").read_text(
        encoding="utf-8")
    active_lines = [ln for ln in init_text.splitlines()
                    if not ln.lstrip().startswith("#")]
    check(not any("load-cwd-lldbinit" in ln and "true" in ln
                  for ln in active_lines),
          "weftforge.lldbinit never enables load-cwd-lldbinit")
    check("command script import tools/mac-xcode/lldb/"
          "weftforge_lldb.py" in init_text,
          "weftforge.lldbinit imports the module (repo-root cwd)")

    # 6. Real lldb batch import when available; SKIP otherwise.
    lldb_bin = shutil.which("lldb")
    if lldb_bin is None:
        print("skip lldb batch import: no lldb binary on PATH "
              "(Mac/Xcode load NOT_VERIFIED)")
    else:
        proc = subprocess.run(
            [lldb_bin, "--batch",
             "-o", "command script import %s" % MODULE,
             "-o", "wf-formatters",
             "-o", "type category list"],
            capture_output=True, text=True, timeout=120)
        out = proc.stdout + proc.stderr
        check(proc.returncode == 0
              and "weftforge_lldb:" in out
              and "wf::ecs::Entity" in out,
              "lldb --batch imports module and lists formatters")
        if proc.returncode != 0 or "weftforge_lldb:" not in out:
            print(out[-2000:])

    return finish()


def finish():
    print("checks=%d failures=%d" % (checks, len(failures)))
    if failures:
        print("X2_LLDB_STATIC_FAIL")
        return 1
    print("X2_LLDB_STATIC_OK (static only; Mac LLDB/Xcode run "
          "NOT_VERIFIED)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
