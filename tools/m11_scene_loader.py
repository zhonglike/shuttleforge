#!/usr/bin/env python3
"""M11 scene loader, first engine-side step (2026-12-24).

Owner directed M11 work start from the scene_prep whitebox data
(saltflat road / diamond beach). This loader turns prep JSON into
an engine scene description: flat entity list (kind, transform,
material reference), material binding validated against
materials.json, sun/fog environment block, camera anchors, and a
deterministic content hash so scene edits are detectable. Named
rejects on missing/non-finite data or unbound materials; entities
outside the declared extent are reported as diagnostics (road
poles legitimately overshoot the diagonal), never silently moved.

Software only: no mesh generation, no RHI/GPU, formal art assets
do not exist yet. Status IMPLEMENTED (loader) / NOT VERIFIED for
rendering quality or real GPU. Run with --self-test.
"""
import hashlib, json, math, os, sys

class SceneError(Exception):
    def __init__(self, code, msg):
        super().__init__(f"{code}: {msg}"); self.code = code

def _finite3(v, what):
    if not (isinstance(v, (list, tuple)) and len(v) == 3
            and all(isinstance(c, (int, float)) and math.isfinite(c)
                    for c in v)):
        raise SceneError("BAD_TRANSFORM", f"{what}: {v!r}")
    return [float(c) for c in v]

def _entity(kind, pos, material, scale=None, rot_deg=None, extra=None):
    e = {"kind": kind, "pos": _finite3(pos, kind), "material": material}
    if scale is not None:
        e["scale_m"] = scale
    if rot_deg is not None:
        e["rot_deg"] = _finite3(rot_deg, kind)
    if extra:
        e["extra"] = extra
    return e

def load_scene(scene, materials):
    """scene/materials: parsed prep dicts. Returns engine scene dict
    with entities, environment, cameras, diagnostics, hash."""
    for key in ("scene", "extent_m", "sun", "fog", "terrain",
                "camera_anchors"):
        if key not in scene:
            raise SceneError("MISSING_FIELD", key)
    name = scene["scene"]
    palette = materials.get(name)
    if not isinstance(palette, dict) or not palette:
        raise SceneError("MISSING_MATERIAL_PALETTE", name)
    extent = scene["extent_m"]
    if not (isinstance(extent, list) and len(extent) == 2
            and all(isinstance(v, (int, float)) and v > 0 for v in extent)):
        raise SceneError("BAD_EXTENT", repr(extent))
    sun, fog = scene["sun"], scene["fog"]
    if not (math.isfinite(sun.get("elevation_deg", float("nan")))
            and math.isfinite(sun.get("azimuth_deg", float("nan")))):
        raise SceneError("BAD_SUN", repr(sun))
    if not (0 < fog.get("start_m", 0) < fog.get("end_m", 0)):
        raise SceneError("BAD_FOG", repr(fog))

    entities = []
    if name == "saltflat_road":
        road = scene["road"]
        entities.append(_entity("terrain", [0, 0, 0], "wet_saltflat",
                                extra=dict(scene["terrain"])))
        entities.append(_entity("road", [0, 0, 0], road["surface"],
                                extra={"from": road["from"], "to": road["to"],
                                       "width_m": road["width_m"]}))
        for p in scene["poles"]:
            entities.append(_entity("power_pole", p["pos"], "concrete_pole",
                                    extra={"id": p["id"],
                                           "height_m": p["height_m"],
                                           "crossarm_y_m": p["crossarm_y_m"]}))
        for w in scene["wires"]:
            pts = [_finite3(pt, "wire") for pt in w["points"]]
            entities.append(_entity("wire", pts[0], "wire",
                                    extra={"from_pole": w["from_pole"],
                                           "points": pts}))
        bs = scene["bus_stop"]
        entities.append(_entity("bus_stop", bs["pos"], "bus_stop_glass",
                                extra={"size_m": bs["size_m"]}))
        vm = scene["vending_machine"]
        entities.append(_entity("vending_machine", vm["pos"],
                                "vending_emissive",
                                extra={"size_m": vm["size_m"],
                                       "emissive_intensity":
                                           vm["emissive_intensity"]}))
        for g in scene["grass_tufts"]:
            entities.append(_entity("grass_tuft", g["pos"], "dry_grass",
                                    extra={"height_m": g["height_m"]}))
    elif name == "diamond_beach":
        entities.append(_entity("terrain", [0, 0, 0], "black_sand_wet",
                                extra=dict(scene["terrain"])))
        entities.append(_entity("ocean", [0, 0, 0], "ocean",
                                extra=dict(scene["ocean"])))
        for c in scene["ice_chunks"]:
            if not (isinstance(c["scale_m"], (int, float))
                    and c["scale_m"] > 0):
                raise SceneError("BAD_SCALE", repr(c.get("id")))
            entities.append(_entity("ice_chunk", c["pos"], "ice",
                                    scale=float(c["scale_m"]),
                                    rot_deg=c["rot_deg"],
                                    extra={"id": c["id"],
                                           "burial_frac": c["burial_frac"],
                                           "in_surf": c["in_surf"],
                                           "noise_seed": c["noise_seed"]}))
    else:
        raise SceneError("UNKNOWN_SCENE", name)

    unbound = sorted({e["material"] for e in entities} - set(palette))
    if unbound:
        raise SceneError("UNBOUND_MATERIAL", ",".join(unbound))
    hx, hz = extent[0] / 2.0, extent[1] / 2.0
    outside = [e["kind"] for e in entities
               if abs(e["pos"][0]) > hx or abs(e["pos"][2]) > hz]
    cameras = []
    for cam in scene["camera_anchors"]:
        if not (0 < cam.get("fov_deg", 0) < 180):
            raise SceneError("BAD_CAMERA", repr(cam.get("name")))
        cameras.append({"name": cam["name"],
                        "pos": _finite3(cam["pos"], "camera"),
                        "look_at": _finite3(cam["look_at"], "camera"),
                        "fov_deg": float(cam["fov_deg"])})
    out = {
        "format": "wf-m11-scene", "version": 1, "scene": name,
        "source_status": scene.get("status"),
        "extent_m": [float(extent[0]), float(extent[1])],
        "environment": {
            "sun_elevation_deg": float(sun["elevation_deg"]),
            "sun_azimuth_deg": float(sun["azimuth_deg"]),
            "fog_start_m": float(fog["start_m"]),
            "fog_end_m": float(fog["end_m"]),
            "fog_type": fog.get("type", "distance"),
        },
        "entities": entities,
        "cameras": cameras,
        "diagnostics": {"entity_count": len(entities),
                        "outside_extent_count": len(outside),
                        "outside_extent_kinds": sorted(set(outside))},
    }
    canon = json.dumps(out, sort_keys=True, separators=(",", ":")).encode()
    out["content_sha256"] = hashlib.sha256(canon).hexdigest()
    return out

def load_scene_files(prep_dir, scene_name):
    with open(os.path.join(prep_dir, f"{scene_name}.json"),
              encoding="utf-8") as f:
        scene = json.load(f)
    with open(os.path.join(prep_dir, "materials.json"),
              encoding="utf-8") as f:
        materials = json.load(f)
    return load_scene(scene, materials)

def _self_test():
    prep = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                        "..", "assets", "scene_prep")
    salt = load_scene_files(prep, "saltflat_road")
    dia = load_scene_files(prep, "diamond_beach")
    # entity census from prep data: terrain+road+29 poles+84 wires
    # +bus_stop+vending+240 grass = 358; terrain+ocean+140 ice = 142
    assert salt["diagnostics"]["entity_count"] == 357, salt["diagnostics"]
    assert dia["diagnostics"]["entity_count"] == 142, dia["diagnostics"]
    assert salt["environment"]["sun_elevation_deg"] == 5.0
    assert dia["environment"]["fog_end_m"] == 460.0
    assert len(salt["cameras"]) == 2 and len(dia["cameras"]) == 2
    # determinism: reload -> identical hash; edit -> hash changes
    assert load_scene_files(prep, "saltflat_road")["content_sha256"] \
        == salt["content_sha256"]
    scene = json.load(open(os.path.join(prep, "diamond_beach.json")))
    mats = json.load(open(os.path.join(prep, "materials.json")))
    scene["ice_chunks"][0]["pos"][0] += 1.0
    assert load_scene(scene, mats)["content_sha256"] != dia["content_sha256"]
    # named rejects
    def code(fn):
        try: fn(); return None
        except SceneError as e: return e.code
    bad = json.loads(json.dumps(scene)); del bad["sun"]
    assert code(lambda: load_scene(bad, mats)) == "MISSING_FIELD"
    bad2 = json.loads(json.dumps(scene))
    bad2["ice_chunks"][0]["pos"] = [float("nan"), 0, 0]
    # json roundtrip turns nan into NaN float on loads in py; direct:
    bad2["ice_chunks"][0]["pos"] = [math.nan, 0, 0]
    assert code(lambda: load_scene(bad2, mats)) == "BAD_TRANSFORM"
    assert code(lambda: load_scene(scene, {})) == "MISSING_MATERIAL_PALETTE"
    mats2 = json.loads(json.dumps(mats)); del mats2["diamond_beach"]["ice"]
    assert code(lambda: load_scene(scene, mats2)) == "UNBOUND_MATERIAL"
    print("M11_SCENE_LOADER SELF-TEST ALL OK (saltflat 357 entities, "
          "diamond 142, deterministic hash, 4 named rejects; "
          "no mesh/GPU, NOT VERIFIED)")

if __name__ == "__main__":
    if "--self-test" in sys.argv:
        _self_test()
    else:
        print(__doc__)
