#!/usr/bin/env python3
"""B1 template instantiation pipeline (condition 3 gap, 2026-12-19).

Contract: instantiate(template_id, version, out_dir)
  -> self-contained generated project dir + GENERATED_MANIFEST.json
     (template id/version, file list + sha256, defaults, resource
      references, named missing items).
Version mismatch / unknown template / non-empty out_dir are named
rejections; never a silent downgrade.

Scope honesty: this generates the project skeleton from the frozen
template identity + design tokens. It does NOT prove formal skin
packs (0/7), audio, Win32 per-class, or real GPU (OV-09 BLOCKED),
and does not upgrade TEMPLATE_VERIFIED (0/7). Generated projects are
deterministic: same input -> byte-identical output (no timestamps).

Condition-4 bridge (2026-12-19): generated projects also carry the
engine-loadable trio (project.wfproj weftforge-project v1 +
assets.manifest.json + scenes/main.wfscene weftforge-scene v1 with
TemplateAnchor material=accent + CameraRig) so wf::editor::
open_project can start the generated project and enter its entry
scene. That is software start/scene-entry only: no formal art, no
gameplay flow beyond open/traverse/save-reopen, no GPU claim.
"""
import hashlib
import json
import os
import sys

# Frozen identities (docs/design/M7_TEMPLATE_OVERALL_MATRIX_B203.md /
# B184 report). Tokens are design defaults, not formal art assets.
TEMPLATES = {
    "modern": dict(
        template_id="WF-M7-TEMPLATE-MODERN-001", version="b156-1bb0a56",
        tier="deep", design_enum=1, role="builtin default/fallback skin",
        tokens={"accent": "#2F6FED", "surface": "#FFFFFF",
                "on_surface": "#14181F", "font": "MiSans",
                "contrast_min": 4.5},
        missing=["formal_skin_pack", "per_class_win32", "real_gpu"],
    ),
    "anime": dict(
        template_id="WF-M7-TEMPLATE-ANIME-001", version="b158-0470477",
        tier="deep", design_enum=0, role="deep skin, full_3d path tested (software)",
        tokens={"accent": "#FF7EB6", "surface": "#FFF7FB",
                "on_surface": "#2A1A22", "font": "MiSans",
                "contrast_min": 4.5},
        missing=["formal_skin_pack", "skin_environment_ui_class",
                 "per_class_win32", "real_gpu"],
    ),
    "sci_fi": dict(
        template_id="WF-M7-TEMPLATE-SCIFI-001", version="b159-eebc9fc",
        tier="deep", design_enum=2, role="deep, not per-class integrated",
        tokens={"accent": "#00C2FF", "surface": "#0B1220",
                "on_surface": "#E6F4FF", "font": "MiSans",
                "contrast_min": 4.5},
        missing=["formal_skin_pack", "per_class_integration",
                 "per_class_win32", "real_gpu"],
    ),
    "military": dict(
        template_id="WF-M7-TEMPLATE-MILITARY-001", version="b160-1db068c",
        tier="standard", design_enum=3, role="standard, not per-class integrated",
        tokens={"accent": "#7A8B3D", "surface": "#1C2016",
                "on_surface": "#EEF2E2", "font": "MiSans",
                "contrast_min": 4.5},
        missing=["formal_skin_pack", "per_class_integration",
                 "per_class_win32", "real_gpu"],
    ),
    "horror": dict(
        template_id="WF-M7-TEMPLATE-HORROR-001", version="b161-9745996",
        tier="standard", design_enum=4, role="standard, audio evidence 0 (OV-09)",
        tokens={"accent": "#B3001B", "surface": "#0A0A0C",
                "on_surface": "#E8E8EA", "font": "MiSans",
                "contrast_min": 4.5},
        missing=["formal_skin_pack", "ambient_audio", "per_class_integration",
                 "per_class_win32", "real_gpu"],
    ),
    "retro_pixel": dict(
        template_id="WF-M7-TEMPLATE-RETRO_PIXEL-001", version="b162-5ec856e",
        tier="standard", design_enum=5, role="standard, pixel sampling defaults",
        tokens={"accent": "#FFCC00", "surface": "#181828",
                "on_surface": "#F8F8F8", "font": "MiSans",
                "contrast_min": 4.5, "pixel_scale": 3,
                "texture_filter": "nearest"},
        missing=["formal_skin_pack", "per_class_integration",
                 "per_class_win32", "real_gpu",
                 "editor_runtime_pixel_consistency"],
    ),
    "cinematic_minimal": dict(
        template_id="WF-M7-TEMPLATE-CINEMATIC_MINIMAL-001",
        version="b163-59f7201", tier="standard", design_enum=6,
        role="standard minimal, checklist still itemised",
        tokens={"accent": "#E8E8E8", "surface": "#101010",
                "on_surface": "#F5F5F5", "font": "MiSans",
                "contrast_min": 4.5},
        missing=["formal_skin_pack", "per_class_integration",
                 "per_class_win32", "real_gpu"],
    ),
}


class InstantiateError(Exception):
    """Named rejection; str starts with the rejection name."""


def _sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _json_bytes(obj) -> bytes:
    return (json.dumps(obj, indent=2, sort_keys=True,
                       ensure_ascii=False) + "\n").encode("utf-8")


def _accent_rgba(hex_color: str) -> list:
    h = hex_color.lstrip("#")
    return [round(int(h[i:i + 2], 16) / 255.0, 6) for i in (0, 2, 4)] + [1.0]


def _engine_scene(name: str, spec: dict) -> dict:
    """weftforge-scene v1 document (src/editor/document_io.cpp format).
    Deterministic identity: salt = first 64 bits of sha256(template_id)."""
    salt = _sha256(spec["template_id"].encode("utf-8"))[:16]
    if int(salt, 16) == 0:
        salt = "0000000000000001"

    def oid(counter: int) -> str:
        return f"{salt}{counter:016x}"

    def obj(counter, obj_name, components, position):
        return {
            "id": oid(counter), "name": obj_name, "parent": None,
            "transform": {"position": position,
                          "rotation": [0.0, 0.0, 0.0, 1.0],
                          "scale": [1.0, 1.0, 1.0]},
            "hidden": False, "locked": False,
            "components": components,
        }

    return {
        "format": "weftforge-scene", "schema_version": 1,
        "scene_id": oid(1), "name": f"{name} Scene",
        "id_salt": salt, "next_id_counter": 4,
        "objects": [
            obj(2, "TemplateAnchor", {"material": {
                "asset": None,
                "base_color": _accent_rgba(spec["tokens"]["accent"]),
                "metallic": 0.0, "roughness": 1.0,
                "emissive": [0.0, 0.0, 0.0]}}, [0.0, 1.0, 0.0]),
            obj(3, "CameraRig", {"camera": {
                "fov_y_degrees": 50.0, "near": 0.05, "far": 200.0}},
                [0.0, 0.0, 0.0]),
        ],
        "lights": {
            "directional": {"direction_to_light": [0.4, 0.8, 0.35],
                            "color": [3.0, 2.9, 2.7]},
            "point": {"position": [2.0, 2.0, 2.0],
                      "color": [1.0, 0.9, 0.8],
                      "intensity": 8.0, "range": 20.0},
        },
    }


def project_files(name: str, spec: dict) -> dict:
    """relpath -> bytes for the generated project (deterministic)."""
    tokens = spec["tokens"]
    manifest_text = (
        "# generated by tools/template_instantiate.py (B1 condition 3)\n"
        f"name = {name}\n"
        "class = full_3d\n"
        f"depth_tier = {spec['tier']}\n"
        "entry_scene = scenes/main.wfscene\n"
        "save_schema_version = 1\n"
        "requires = assets>=1.0\n"
    )
    checklist = [
        {"item": "ui_tokens", "state": "present", "path": "ui/tokens.json"},
        {"item": "entry_scene", "state": "present",
         "path": "scenes/main.wfscene"},
        {"item": "default_config", "state": "present",
         "path": "config/defaults.json"},
        {"item": "template_manifest", "state": "present",
         "path": "template.manifest"},
        {"item": "default_behaviour_entry", "state": "present",
         "path": "project.wfproj.json"},
        {"item": "engine_project_file", "state": "present",
         "path": "project.wfproj"},
        {"item": "engine_asset_manifest", "state": "present",
         "path": "assets.manifest.json"},
        {"item": "engine_entry_scene", "state": "present",
         "path": "scenes/main.wfscene"},
    ] + [{"item": m, "state": "missing_named", "path": None}
         for m in spec["missing"]]
    files = {
        "template.manifest": manifest_text.encode("utf-8"),
        "project.wfproj.json": _json_bytes({
            "template_id": spec["template_id"],
            "template_name": name,
            "template_version": spec["version"],
            "tier": spec["tier"],
            "entry_scene": "scenes/main.wfscene",
            "save_schema_version": 1,
            "default_behaviour": "enter_entry_scene_with_template_tokens",
            "scope": "SOFTWARE_SKELETON_NOT_FORMAL_ART",
        }),
        "project.wfproj": _json_bytes({
            "format": "weftforge-project", "schema_version": 1,
            "name": name, "default_scene": "main.wfscene",
            "scenes": ["main.wfscene"],
        }),
        "assets.manifest.json": _json_bytes({
            "format": "weftforge-asset-manifest", "schema_version": 1,
            "assets": [],
        }),
        "scenes/main.wfscene": _json_bytes(_engine_scene(name, spec)),
        "ui/tokens.json": _json_bytes(tokens),
        "config/defaults.json": _json_bytes({
            "font": tokens["font"],
            "contrast_min": tokens["contrast_min"],
            "accent": tokens["accent"],
            **({"pixel_scale": tokens["pixel_scale"],
                "texture_filter": tokens["texture_filter"]}
               if "pixel_scale" in tokens else {}),
        }),
        "content_checklist.json": _json_bytes({
            "template_name": name, "items": checklist}),
        "README.md": (
            f"# {name} (generated from {spec['template_id']} "
            f"{spec['version']})\n\n"
            "Generated by `tools/template_instantiate.py`. "
            "Software skeleton only: formal skin pack / audio / "
            "per-class Win32 / real GPU are named missing in "
            "`content_checklist.json` (OV-09), not silently skipped.\n\n"
            "Verify: `python3 tools/template_instantiate.py verify "
            "<this_dir>`\n"
            "Start/scene-entry check: `python3 "
            "tools/b1_cond4_check.py` (engine open_project on a "
            "scratch copy; software only, no GPU/formal-art claim).\n"
        ).encode("utf-8"),
    }
    return files


def instantiate(name: str, version: str, out_dir: str) -> dict:
    if name not in TEMPLATES:
        raise InstantiateError(f"UNKNOWN_TEMPLATE: {name!r}")
    spec = TEMPLATES[name]
    if version != spec["version"]:
        raise InstantiateError(
            f"VERSION_MISMATCH: {name} frozen={spec['version']} "
            f"requested={version!r} (no silent downgrade)")
    if os.path.isdir(out_dir) and os.listdir(out_dir):
        raise InstantiateError(f"OUT_DIR_NOT_EMPTY: {out_dir}")
    files = project_files(name, spec)
    os.makedirs(out_dir, exist_ok=True)
    entries = []
    for rel in sorted(files):
        path = os.path.join(out_dir, rel)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "wb") as fh:
            fh.write(files[rel])
        entries.append({"path": rel, "bytes": len(files[rel]),
                        "sha256": _sha256(files[rel])})
    generated = {
        "template_name": name,
        "template_id": spec["template_id"],
        "template_version": spec["version"],
        "tier": spec["tier"],
        "role": spec["role"],
        "files": entries,
        "defaults": spec["tokens"],
        "resource_refs": ["ui/tokens.json", "scenes/main.wfscene",
                          "config/defaults.json"],
        "missing_named": spec["missing"],
        "scope": "CONDITION3_GENERATION_PLUS_COND4_ENGINE_TRIO_NOT_VERIFIED",
    }
    with open(os.path.join(out_dir, "GENERATED_MANIFEST.json"), "wb") as fh:
        fh.write(_json_bytes(generated))
    return generated


def verify(out_dir: str) -> list:
    """Rehash + three-way defaults consistency. Returns problem list."""
    problems = []
    mpath = os.path.join(out_dir, "GENERATED_MANIFEST.json")
    if not os.path.isfile(mpath):
        return ["MISSING_GENERATED_MANIFEST"]
    with open(mpath, encoding="utf-8") as fh:
        gen = json.load(fh)
    for entry in gen["files"]:
        path = os.path.join(out_dir, entry["path"])
        if not os.path.isfile(path):
            problems.append(f"MISSING_FILE:{entry['path']}")
            continue
        with open(path, "rb") as fh:
            data = fh.read()
        if _sha256(data) != entry["sha256"]:
            problems.append(f"HASH_MISMATCH:{entry['path']}")
    # Condition-5 partial: manifest defaults vs generated config vs
    # scene tokens must agree (editor display side NOT covered here).
    try:
        with open(os.path.join(out_dir, "config/defaults.json"),
                  encoding="utf-8") as fh:
            defaults = json.load(fh)
        with open(os.path.join(out_dir, "scenes/main.wfscene"),
                  encoding="utf-8") as fh:
            scene = json.load(fh)
        with open(os.path.join(out_dir, "ui/tokens.json"),
                  encoding="utf-8") as fh:
            tokens = json.load(fh)
        if not (gen["defaults"]["accent"] == defaults["accent"]
                == tokens["accent"]):
            problems.append("DEFAULTS_DISAGREE:accent")
        # Engine scene anchor material must carry the accent colour.
        anchor = next((o for o in scene.get("objects", [])
                       if o.get("name") == "TemplateAnchor"), None)
        if scene.get("format") != "weftforge-scene" or anchor is None:
            problems.append("ENGINE_SCENE_MISSING_ANCHOR")
        else:
            want = _accent_rgba(tokens["accent"])
            got = anchor["components"]["material"]["base_color"]
            if any(abs(g - w) > 1.0 / 255.0 for g, w in zip(got, want)):
                problems.append("DEFAULTS_DISAGREE:scene_accent")
        if defaults["font"] != tokens["font"]:
            problems.append("DEFAULTS_DISAGREE:font")
        if defaults["contrast_min"] != tokens["contrast_min"]:
            problems.append("DEFAULTS_DISAGREE:contrast_min")
    except (OSError, KeyError, json.JSONDecodeError) as exc:
        problems.append(f"CONSISTENCY_READ_ERROR:{exc}")
    return problems


def main(argv) -> int:
    if len(argv) == 5 and argv[1] == "instantiate":
        try:
            gen = instantiate(argv[2], argv[3], argv[4])
        except InstantiateError as exc:
            print(f"REJECTED {exc}")
            return 1
        print(f"INSTANTIATED {gen['template_name']} "
              f"{gen['template_version']} files={len(gen['files'])} "
              f"missing_named={len(gen['missing_named'])}")
        return 0
    if len(argv) == 3 and argv[1] == "verify":
        problems = verify(argv[2])
        if problems:
            print("VERIFY_FAIL " + " ".join(problems))
            return 1
        print(f"VERIFY_OK {argv[2]}")
        return 0
    if len(argv) == 2 and argv[1] == "list":
        for name in sorted(TEMPLATES):
            s = TEMPLATES[name]
            print(f"{name} {s['template_id']} {s['version']} {s['tier']}")
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
