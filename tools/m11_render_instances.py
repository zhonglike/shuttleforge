#!/usr/bin/env python3
"""M11+ loader entities -> render instance list (2026-12-25).

Runs the M11 scene loader over both scene_prep scenes and
maps every entity to a render instance: geometry stand-in
kind, material binding, transform, and the formal-asset
gap that production still owes. Mirrors
wf::milestone::geometry_for_kind in
include/weftforge/render/m8_m11_advance.h. Every instance
is formal_asset=false: simplified geometry / procedural
material only, formal art does not exist yet.

Usage: m11_render_instances.py [out.json] | --self-test
"""
import json, os, sys
from collections import Counter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from m11_scene_loader import load_scene_files  # noqa: E402

GEOMETRY = {
    "terrain": ("plane", "procedural plane; no heightfield mesh/displacement asset"),
    "road": ("plane", "procedural plane; no heightfield mesh/displacement asset"),
    "ocean": ("plane", "procedural plane; no heightfield mesh/displacement asset"),
    "grass_tuft": ("pyramid", "pyramid stand-in; no blade cards/alpha texture"),
    "ice_chunk": ("octahedron",
                  "octahedron stand-in; no sculpted ice mesh, no true SSS/refraction"),
    "wire": ("wire_segment", "thin-box segment; no catenary tube mesh"),
}
DEFAULT = ("box", "box stand-in; no formal mesh/UV/texture set")
TRIANGLES = {"plane": 2, "pyramid": 4, "octahedron": 8,
             "wire_segment": 12, "box": 12}


def scale_of(entity, extent):
    kind = entity["kind"]
    extra = entity.get("extra", {})
    if kind in ("terrain", "ocean"):
        return [extent[0], 0.1, extent[1]]
    if kind == "road":
        return [700.0, 0.05, float(extra.get("width_m", 7.0))]
    if kind == "power_pole":
        return [0.35, float(extra.get("height_m", 8.0)), 0.35]
    if kind in ("bus_stop", "vending_machine"):
        size = extra.get("size_m", [1.0, 2.0, 1.0])
        return [float(size[0]), float(size[1]), float(size[2])]
    if kind == "grass_tuft":
        return [0.5, float(extra.get("height_m", 0.45)), 0.5]
    if kind == "ice_chunk":
        s = float(entity.get("scale_m", 1.0))
        return [s, s * 0.75, s * 0.9]
    return [1.0, 1.0, 1.0]


def build_instances(prep_dir):
    scenes = []
    for name in ("saltflat_road", "diamond_beach"):
        scene = load_scene_files(prep_dir, name)
        instances = []
        for e in scene["entities"]:
            geometry, gap = GEOMETRY.get(e["kind"], DEFAULT)
            inst = {
                "kind": e["kind"],
                "material": e["material"],
                "geometry": geometry,
                "pos": e["pos"],
                "scale_m": scale_of(e, scene["extent_m"]),
                "rot_y_deg": (e.get("rot_deg") or [0, 0, 0])[1],
                "formal_asset": False,
                "gap": gap,
                "triangles": TRIANGLES[geometry],
            }
            if e["kind"] == "wire":
                pts = e["extra"]["points"]
                inst["wire_from"] = pts[0]
                inst["wire_to"] = pts[-1]
                inst["wire_points"] = len(pts)
            instances.append(inst)
        scenes.append({
            "scene": name,
            "content_sha256": scene["content_sha256"],
            "environment": scene["environment"],
            "cameras": scene["cameras"],
            "diagnostics": scene["diagnostics"],
            "instance_count": len(instances),
            "triangle_count": sum(i["triangles"] for i in instances),
            "geometry_counts": dict(sorted(Counter(
                i["geometry"] for i in instances).items())),
            "material_counts": dict(sorted(Counter(
                i["material"] for i in instances).items())),
            "gap_counts": dict(sorted(Counter(
                i["gap"] for i in instances).items())),
            "instances": instances,
        })
    return {"format": "wf-m11-render-instances", "version": 1,
            "formal_assets": 0, "scenes": scenes}


def _self_test():
    prep = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                        "..", "assets", "scene_prep")
    doc = build_instances(prep)
    salt, dia = doc["scenes"]
    assert salt["instance_count"] == 357, salt["instance_count"]
    assert dia["instance_count"] == 142, dia["instance_count"]
    assert doc["formal_assets"] == 0
    assert all(not i["formal_asset"] and i["gap"]
               for s in doc["scenes"] for i in s["instances"])
    assert salt["geometry_counts"]["pyramid"] == 240
    assert salt["geometry_counts"]["wire_segment"] == 84
    assert dia["geometry_counts"]["octahedron"] == 140
    # Deterministic rebuild.
    assert build_instances(prep) == doc
    print("M11_RENDER_INSTANCES SELF-TEST ALL OK "
          f"(saltflat 357 instances/{salt['triangle_count']} tris, "
          f"diamond 142/{dia['triangle_count']} tris, "
          "formal_assets=0, gaps itemized; NOT VERIFIED rendering)")


if __name__ == "__main__":
    if "--self-test" in sys.argv:
        _self_test()
    else:
        prep = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                            "..", "assets", "scene_prep")
        doc = build_instances(prep)
        text = json.dumps(doc, ensure_ascii=False, indent=1, sort_keys=True)
        if len(sys.argv) > 1:
            with open(sys.argv[1], "w", encoding="utf-8") as f:
                f.write(text + "\n")
            for s in doc["scenes"]:
                print(s["scene"], s["instance_count"], "instances",
                      s["triangle_count"], "triangles",
                      s["geometry_counts"])
        else:
            print(text)
