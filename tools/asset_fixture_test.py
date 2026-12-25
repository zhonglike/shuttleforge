#!/usr/bin/env python3
"""SYNTHETIC TEST FIXTURE asset reference/error-handling test (B102).

Synthetic in-memory GLB structures only. NOT formal asset samples,
must not count toward per-carrier formal asset acceptance.
Exit 0 = all synthetic cases behave as expected.
"""
import copy, json, struct, sys
sys.path.insert(0, "tools")
from glb_regression_test import parse, check_refs

BASE = {
    "asset": {"version": "2.0"},
    "buffers": [{"byteLength": 16}],
    "bufferViews": [{"buffer": 0, "byteOffset": 0, "byteLength": 16}],
    "accessors": [{"bufferView": 0, "componentType": 5126, "count": 1, "type": "SCALAR"}],
    "images": [{"bufferView": 0, "mimeType": "image/png"}],
    "textures": [{"source": 0}],
    "materials": [{"pbrMetallicRoughness": {"baseColorTexture": {"index": 0}}}],
    "meshes": [{"primitives": [{"attributes": {"POSITION": 0}, "indices": 0, "material": 0}]}],
    "nodes": [{"mesh": 0}],
    "scenes": [{"nodes": [0]}],
}

def make_glb(g):
    js = json.dumps(g).encode()
    js += b" " * ((4 - len(js) % 4) % 4)
    bin_chunk = b"\x00" * 16
    total = 12 + 8 + len(js) + 8 + len(bin_chunk)
    return (struct.pack("<III", 0x46546C67, 2, total)
            + struct.pack("<II", len(js), 0x4E4F534A) + js
            + struct.pack("<II", len(bin_chunk), 0x004E4942) + bin_chunk)

def main():
    print("SYNTHETIC TEST FIXTURE - not formal asset evidence")
    fails = 0
    # positive synthetic
    g, bin_len = parse(make_glb(BASE))
    errs, ext = check_refs(g, bin_len)
    ok = errs == [] and all(u is None for u in ext)
    print(f"synthetic positive errs={errs} ext={ext} {'ok' if ok else 'FAIL'}")
    fails += 0 if ok else 1
    mutations = []
    m = copy.deepcopy(BASE); m["bufferViews"][0]["byteLength"] = 9999
    mutations.append(("bufferView_oob", m, "bufferView0_oob"))
    m = copy.deepcopy(BASE); m["accessors"][0]["bufferView"] = 7
    mutations.append(("accessor_bad_bv", m, "accessor0_bad_bv"))
    m = copy.deepcopy(BASE); m["textures"][0]["source"] = 9
    mutations.append(("texture_bad_image", m, "texture0_bad_image"))
    m = copy.deepcopy(BASE); m["meshes"][0]["primitives"][0]["attributes"]["POSITION"] = 5
    mutations.append(("attr_bad_accessor", m, "mesh0prim0_POSITION_bad_accessor"))
    m = copy.deepcopy(BASE); m["meshes"][0]["primitives"][0]["material"] = 4
    mutations.append(("material_bad", m, "mesh0prim0_material_bad"))
    m = copy.deepcopy(BASE); m["nodes"][0]["mesh"] = 3
    mutations.append(("node_bad_mesh", m, "node0_bad_mesh"))
    for name, mut, expect in mutations:
        g, bin_len = parse(make_glb(mut))
        errs, _ = check_refs(g, bin_len)
        ok = expect in errs
        print(f"synthetic neg {name} errs={errs} expect {expect} {'ok' if ok else 'FAIL'}")
        fails += 0 if ok else 1
    # external uri detection (synthetic)
    m = copy.deepcopy(BASE); m["images"][0] = {"uri": "external.png"}
    g, bin_len = parse(make_glb(m))
    _, ext = check_refs(g, bin_len)
    ok = "external.png" in ext
    print(f"synthetic external_uri ext={ext} {'ok' if ok else 'FAIL'}")
    fails += 0 if ok else 1
    print("ASSET_FIXTURE", "PASS" if fails == 0 else "FAIL", f"cases={2 + len(mutations)} fails={fails}")
    return 0 if fails == 0 else 1

if __name__ == "__main__":
    sys.exit(main())
