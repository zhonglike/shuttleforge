#!/usr/bin/env python3
"""B11-04 skin carrier prototype self-tests."""
import json
import os
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from skin_prototype import SkinCarrier, SkinError, default_skin

passed = 0


def check(name, cond):
    global passed
    assert cond, name
    passed += 1
    print(f"ok {name}")


def anime_skin():
    skin = default_skin()
    skin["design_template"] = "anime"
    skin["tokens"]["palette.accent"] = "#ff7ab6"
    skin["tokens"]["layout.corner_radius"] = 16
    return skin


carrier = SkinCarrier()
check("default is modern", carrier.design_template == "modern")
check("default token", carrier.token("palette.accent") == "#4da3ff")

carrier.load_text(json.dumps(anime_skin()), source="anime.json")
check("switch to anime", carrier.design_template == "anime")
check("switched token", carrier.token("palette.accent") == "#ff7ab6")
check("source recorded", carrier.source == "anime.json")

# Invalid skins: named rejection, active retained.
for name, mutate in [
    ("bad schema", lambda s: s.update(schema="wf-skin v9")),
    ("unknown design", lambda s: s.update(design_template="cyberpunk")),
    ("missing token", lambda s: s["tokens"].pop("font.family")),
    ("invalid token", lambda s: s["tokens"].update(
        **{"layout.spacing": -1})),
]:
    bad = anime_skin()
    mutate(bad)
    try:
        carrier.load_text(json.dumps(bad))
        raise AssertionError(f"{name} not rejected")
    except SkinError:
        pass
    check(f"{name} rejected, retained",
          carrier.design_template == "anime"
          and carrier.token("palette.accent") == "#ff7ab6")

try:
    carrier.load_text("{not json")
    raise AssertionError("parse error not rejected")
except SkinError:
    pass
check("parse error rejected, retained",
      carrier.design_template == "anime")

# File load + missing file rejection + explicit fallback.
with tempfile.TemporaryDirectory() as tmp:
    path = os.path.join(tmp, "scifi.json")
    skin = default_skin()
    skin["design_template"] = "sci_fi"
    with open(path, "w", encoding="utf-8") as fh:
        json.dump(skin, fh)
    carrier.load_file(path)
    check("file load sci_fi", carrier.design_template == "sci_fi")
    try:
        carrier.load_file(os.path.join(tmp, "gone.json"))
        raise AssertionError("missing file not rejected")
    except SkinError:
        pass
    check("missing file rejected, retained",
          carrier.design_template == "sci_fi")

msg = carrier.fallback_to_default("active skin removed")
check("fallback to default", carrier.design_template == "modern"
      and carrier.fallback_count == 1 and "fallback" in msg)

try:
    carrier.token("palette.nope")
    raise AssertionError("unknown token not rejected")
except SkinError:
    pass
check("unknown token named rejection", True)

print(f"skin prototype self-tests: {passed} passed "
      "[isolated prototype, NOT VERIFIED]")
