#!/usr/bin/env python3
"""Offline .wfscene validator mirroring editor document_io named rejects.

Software-side toolchain check only: validates format/schema_version,
required fields, finite numeric arrays, unique object ids. Does not
claim editor runtime or rendering verification.
Usage: scene_validate.py <file.wfscene> [...]  exit 0 all ok, 1 reject.
"""
import json, math, sys

def check(path):
    try:
        d = json.load(open(path))
    except Exception as e:
        return f"REJECT {path}: invalid_json {e}"
    if d.get("format") != "weftforge-scene":
        return f"REJECT {path}: bad_format {d.get('format')!r}"
    if not isinstance(d.get("schema_version"), int):
        return f"REJECT {path}: schema_version_not_int"
    for f in ("name", "scene_id", "objects", "lights"):
        if f not in d:
            return f"REJECT {path}: missing_field {f}"
    if not isinstance(d["objects"], list):
        return f"REJECT {path}: objects_not_list"
    ids = set()
    def finite(x):
        if isinstance(x, float):
            return math.isfinite(x)
        if isinstance(x, list):
            return all(finite(v) for v in x)
        if isinstance(x, dict):
            return all(finite(v) for v in x.values())
        return True
    if not finite(d):
        return f"REJECT {path}: non_finite_number"
    for o in d["objects"]:
        oid = o.get("id")
        if oid is None:
            return f"REJECT {path}: object_missing_id"
        if oid in ids:
            return f"REJECT {path}: duplicate_object_id {oid}"
        ids.add(oid)
    return f"OK {path} objects={len(d['objects'])} schema={d['schema_version']}"

if __name__ == "__main__":
    rc = 0
    for p in sys.argv[1:]:
        r = check(p)
        print(r)
        if r.startswith("REJECT"):
            rc = 1
    sys.exit(rc)
